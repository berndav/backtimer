#include "sessionlog.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJSEngine>
#include <QSettings>
#include <QStandardPaths>
#include <QSysInfo>

Q_LOGGING_CATEGORY(lcAction, "backtimer.action", QtInfoMsg)
Q_LOGGING_CATEGORY(lcApp, "backtimer.app", QtInfoMsg)

namespace {

QtMessageHandler s_previous = nullptr;
const QString kFolderKey = QStringLiteral("files/logFolder");

} // namespace

SessionLog::SessionLog(QObject *parent)
    : QObject(parent)
    , m_folder(QSettings().value(kFolderKey).toString())
{
}

SessionLog *SessionLog::instance()
{
    static SessionLog *log = new SessionLog(QCoreApplication::instance());
    return log;
}

SessionLog *SessionLog::create(QQmlEngine *, QJSEngine *)
{
    SessionLog *log = instance();
    QJSEngine::setObjectOwnership(log, QJSEngine::CppOwnership);
    return log;
}

// ----------------------------------------------------------- pure helpers

bool SessionLog::shouldRecord(QtMsgType type, const char *category)
{
    if (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg)
        return true;
    return category && qstrncmp(category, "backtimer.", 10) == 0;
}

QString SessionLog::formatLine(const QDateTime &when, QtMsgType type, const char *category,
                               const QString &message)
{
    QString level;
    switch (type) {
    case QtDebugMsg: level = QStringLiteral("DEBUG"); break;
    case QtInfoMsg: level = QStringLiteral("INFO"); break;
    case QtWarningMsg: level = QStringLiteral("WARN"); break;
    case QtCriticalMsg: level = QStringLiteral("ERROR"); break;
    case QtFatalMsg: level = QStringLiteral("FATAL"); break;
    }
    QString cat = QString::fromLatin1(category ? category : "default");
    if (cat.startsWith(QLatin1String("backtimer.")))
        cat = cat.mid(10);
    return QStringLiteral("%1  %2  %3  %4")
        .arg(when.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")), level.leftJustified(5),
             cat.leftJustified(6), message);
}

QString SessionLog::fileNameFor(const QDateTime &started)
{
    // No colons: Finder shows them as slashes.
    return QStringLiteral("Backtimer %1.log").arg(started.toString(QStringLiteral("yyyy-MM-dd HH.mm.ss")));
}

// ----------------------------------------------------------------- folder

QString SessionLog::defaultFolder()
{
#ifdef Q_OS_MACOS
    return QDir::homePath() + QStringLiteral("/Library/Logs/Backtimer");
#else
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/logs");
#endif
}

QString SessionLog::effectiveFolder() const
{
    const QString path = filePath();
    return path.isEmpty() ? (m_folder.isEmpty() ? defaultFolder() : m_folder)
                          : QFileInfo(path).absolutePath();
}

QString SessionLog::filePath() const
{
    QMutexLocker lock(&m_mutex);
    return m_file.isOpen() ? m_file.fileName() : QString();
}

// A new folder takes effect at once: this file ends with a pointer to the new
// one, which starts with a pointer back.
void SessionLog::setFolder(const QString &folder)
{
    const QString cleaned = QDir::cleanPath(folder.trimmed());
    const QString value = folder.trimmed().isEmpty() || cleaned == QDir::cleanPath(defaultFolder())
                          ? QString() : cleaned;
    if (value == m_folder)
        return;
    m_folder = value;
    QSettings().setValue(kFolderKey, m_folder);
    emit folderChanged();
    qCInfo(lcAction).noquote() << "Log folder:" << QDir::toNativeSeparators(m_folder.isEmpty() ? defaultFolder() : m_folder);

    if (!m_begun)
        return;
    const QString oldPath = filePath();
    const QString newFolder = m_folder.isEmpty() ? defaultFolder() : m_folder;
    if (QFileInfo(oldPath).absolutePath() == QDir(newFolder).absolutePath())
        return;
    write(formatLine(QDateTime::currentDateTime(), QtInfoMsg, "backtimer.app",
                     QStringLiteral("Log continues in %1").arg(QDir::toNativeSeparators(newFolder))));
    openIn(newFolder, QStringLiteral("Log continued from %1").arg(QDir::toNativeSeparators(oldPath)));
}

// --------------------------------------------------------------- session

void SessionLog::begin()
{
    if (m_begun)
        return;
    m_begun = true;
    m_started = QDateTime::currentDateTime();
    s_previous = qInstallMessageHandler(&SessionLog::handler);

    openIn(m_folder.isEmpty() ? defaultFolder() : m_folder, QString());
    qCInfo(lcApp).noquote() << QStringLiteral("Backtimer %1 started (Qt %2, %3)")
                                   .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion()),
                                        QSysInfo::prettyProductName());
    const QString path = filePath();
    qCInfo(lcApp).noquote() << "Session log:" << (path.isEmpty() ? QStringLiteral("none") : QDir::toNativeSeparators(path));

    connect(qApp, &QCoreApplication::aboutToQuit, this, &SessionLog::end);
}

void SessionLog::end()
{
    if (!m_begun)
        return;
    qCInfo(lcApp) << "Backtimer quit";
    QMutexLocker lock(&m_mutex);
    m_file.close();
}

bool SessionLog::openIn(const QString &folder, const QString &header)
{
    QString error;
    QString path;
    for (const QString &dir : { folder, defaultFolder() }) {
        if (!QDir().mkpath(dir)) {
            error = tr("Cannot create log folder %1").arg(QDir::toNativeSeparators(dir));
            continue;
        }
        path = QDir(dir).filePath(fileNameFor(m_started));
        {
            QMutexLocker lock(&m_mutex);
            m_file.close();
            m_file.setFileName(path);
            if (m_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
                break;
            error = tr("Cannot write log file %1: %2").arg(QDir::toNativeSeparators(path), m_file.errorString());
        }
        path.clear();
        if (dir == defaultFolder())
            break;
    }
    emit filePathChanged();
    if (path.isEmpty()) {
        setError(error);
        return false;
    }
    if (path != QDir(folder).filePath(fileNameFor(m_started)))
        setError(error + tr(" — using %1").arg(QDir::toNativeSeparators(defaultFolder())));
    else
        setError(QString());
    if (!header.isEmpty())
        write(formatLine(QDateTime::currentDateTime(), QtInfoMsg, "backtimer.app", header));
    return true;
}

void SessionLog::setError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
    if (!message.isEmpty())
        qCWarning(lcApp).noquote() << message; // reaches the system log even with no file
}

void SessionLog::write(const QString &line)
{
    QMutexLocker lock(&m_mutex);
    if (!m_file.isOpen())
        return;
    m_file.write(line.toUtf8());
    m_file.write("\n");
    m_file.flush();
}

void SessionLog::handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (shouldRecord(type, context.category))
        instance()->write(formatLine(QDateTime::currentDateTime(), type, context.category, message));
    if (s_previous)
        s_previous(type, context, message);
}

// -------------------------------------------------------------------- QML

void SessionLog::action(const QString &text)
{
    qCInfo(lcAction).noquote() << text;
}

void SessionLog::event(const QString &text)
{
    qCInfo(lcApp).noquote() << text;
}
