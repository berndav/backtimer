#pragma once

#include <QDateTime>
#include <QFile>
#include <QLoggingCategory>
#include <QMutex>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

// What the operator did: transport, edits, files, preferences.
Q_DECLARE_LOGGING_CATEGORY(lcAction)
// The app itself: start, quit, the log file, errors.
Q_DECLARE_LOGGING_CATEGORY(lcApp)

// One log file per session, from start-up to quit, recording every user action
// (category backtimer.action) and system events (backtimer.app, .ntp, .tc,
// plus any warning from anywhere, QML included).
//
// It works through Qt's own logging: begin() installs a message handler that
// appends each message to the session file and then passes it on to Qt's
// default handler, so everything also reaches the system log (macOS unified
// logging: Console.app, filtered by process "Backtimer") or the terminal.
//
// The file is "Backtimer yyyy-MM-dd hh.mm.ss.log" in the folder chosen in
// Preferences > Files (QSettings "files/logFolder"; empty = defaultFolder,
// ~/Library/Logs/Backtimer on macOS). Every line is flushed as it is written,
// so the log is complete up to the moment of a crash. Old logs are kept.
class SessionLog : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(QString defaultFolder READ defaultFolder CONSTANT)
    Q_PROPERTY(QString effectiveFolder READ effectiveFolder NOTIFY filePathChanged)
    Q_PROPERTY(QString filePath READ filePath NOTIFY filePathChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    // The one instance, created in main() before anything else logs.
    static SessionLog *instance();
    // QML singleton: the same instance (owned by C++).
    static SessionLog *create(QQmlEngine *, QJSEngine *);

    // Opens the session file and starts recording. Call once, early in main().
    void begin();
    // Writes the closing line. Called when the app quits.
    void end();

    // The folder as set ("" = the default).
    QString folder() const { return m_folder; }
    void setFolder(const QString &folder);
    static QString defaultFolder();
    // Where this session's file actually is (the default if the chosen folder
    // can't be used).
    QString effectiveFolder() const;
    QString filePath() const;
    QString lastError() const { return m_lastError; }

    // From QML: record a user action / an app event.
    Q_INVOKABLE void action(const QString &text);
    Q_INVOKABLE void event(const QString &text);

    // ---- Pure helpers (unit-tested)

    // Whether a message goes in the file: everything from backtimer.*, and
    // warnings or worse from any category.
    static bool shouldRecord(QtMsgType type, const char *category);
    // "2026-12-16 18:02:13.250  INFO   action  Start: …"
    static QString formatLine(const QDateTime &when, QtMsgType type, const char *category,
                              const QString &message);
    static QString fileNameFor(const QDateTime &started);

signals:
    void folderChanged();
    void filePathChanged();
    void lastErrorChanged();

private:
    explicit SessionLog(QObject *parent = nullptr);

    static void handler(QtMsgType type, const QMessageLogContext &context, const QString &message);
    void write(const QString &line);
    // Opens a new file for this session in folder (or the default folder).
    bool openIn(const QString &folder, const QString &header);
    void setError(const QString &message);

    mutable QMutex m_mutex; // guards m_file: messages come from any thread
    QFile m_file;
    QString m_folder;
    QString m_lastError;
    QDateTime m_started;
    bool m_begun = false;
};
