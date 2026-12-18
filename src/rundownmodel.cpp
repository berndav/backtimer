#include "rundownmodel.h"
#include "sessionlog.h"
#include "timeutil.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {
const QTime kDefaultStart(18, 0, 0);
const QTime kDefaultEnd(18, 30, 0);

QString quoted(const QString &s)
{
    return QLatin1Char('"') + s + QLatin1Char('"');
}

QString pathFromUrl(const QUrl &url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}
} // namespace

RundownModel::RundownModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_start(kDefaultStart)
    , m_end(kDefaultEnd)
{
    m_items.append(makeItem(QStringLiteral("1")));
}

ShowItem RundownModel::makeItem(const QString &number)
{
    ShowItem it;
    it.number = number;
    return it;
}

// ---------------------------------------------------------------- model API

int RundownModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant RundownModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};

    const ShowItem &it = m_items.at(index.row());
    switch (role) {
    case NumberRole:
        return it.number;
    case Qt::DisplayRole:
    case Qt::EditRole:
    case DescriptionRole:
        return it.description;
    case SecondsRole:
        return it.seconds;
    case LengthTextRole:
        return TimeUtil::formatLength(it.seconds);
    case BigTimerRole:
        return it.bigTimer;
    case BacktimeRole:
        return backtimeText(index.row());
    default:
        return {};
    }
}

bool RundownModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return false;

    ShowItem &it = m_items[index.row()];
    QList<int> changedRoles;
    bool timing = false;

    switch (role) {
    case NumberRole: {
        const QString v = value.toString().trimmed();
        if (v == it.number)
            return true;
        qCInfo(lcAction).noquote() << "Item" << index.row() + 1 << "number:" << quoted(it.number) << "->" << quoted(v);
        it.number = v;
        changedRoles = { NumberRole };
        break;
    }
    case Qt::EditRole:
    case DescriptionRole: {
        const QString v = value.toString();
        if (v == it.description)
            return true;
        qCInfo(lcAction).noquote() << "Item" << index.row() + 1 << "description:" << quoted(it.description)
                                   << "->" << quoted(v);
        it.description = v;
        changedRoles = { DescriptionRole, Qt::DisplayRole };
        break;
    }
    case SecondsRole:
    case LengthTextRole: {
        const int secs = role == SecondsRole ? value.toInt()
                                             : TimeUtil::parseDuration(value.toString());
        if (secs < 0)
            return false;
        if (secs == it.seconds)
            return true;
        qCInfo(lcAction).noquote() << "Item" << index.row() + 1 << quoted(it.description) << "length:"
                                   << TimeUtil::formatLength(it.seconds) << "->" << TimeUtil::formatLength(secs);
        it.seconds = secs;
        changedRoles = { SecondsRole, LengthTextRole };
        timing = true;
        break;
    }
    case BigTimerRole: {
        const bool v = value.toBool();
        if (v == it.bigTimer)
            return true;
        qCInfo(lcAction).noquote() << "Item" << index.row() + 1 << quoted(it.description) << "big timer:"
                                   << (v ? "on" : "off");
        it.bigTimer = v;
        changedRoles = { BigTimerRole };
        break;
    }
    default:
        return false;
    }

    emit dataChanged(index, index, changedRoles);
    if (timing)
        timingsChanged();
    setModified(true);
    return true;
}

Qt::ItemFlags RundownModel::flags(const QModelIndex &index) const
{
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

QHash<int, QByteArray> RundownModel::roleNames() const
{
    return {
        { NumberRole, "number" },
        { DescriptionRole, "description" },
        { SecondsRole, "seconds" },
        { LengthTextRole, "lengthText" },
        { BigTimerRole, "bigTimer" },
        { BacktimeRole, "backtime" },
    };
}

// ------------------------------------------------------------------ timing

int RundownModel::totalSeconds() const
{
    return secondsFrom(0);
}

int RundownModel::secondsFrom(int row) const
{
    int total = 0;
    for (int i = qMax(0, row); i < m_items.size(); ++i)
        total += m_items.at(i).seconds;
    return total;
}

int RundownModel::showLengthSeconds() const
{
    int secs = m_start.secsTo(m_end);
    if (secs <= 0) // show runs past midnight
        secs += 24 * 3600;
    return secs;
}

int RundownModel::plannedPadSeconds() const
{
    return showLengthSeconds() - totalSeconds();
}

QString RundownModel::totalText() const
{
    return TimeUtil::formatSpan(totalSeconds());
}

QString RundownModel::startTimeText() const
{
    return TimeUtil::formatClock(m_start);
}

QString RundownModel::endTimeText() const
{
    return TimeUtil::formatClock(m_end);
}

// Backtime = the time of day an item must start for the show to finish on time.
QString RundownModel::backtimeText(int row) const
{
    return TimeUtil::formatClock(m_end.addSecs(-secondsFrom(row)));
}

void RundownModel::timingsChanged()
{
    if (!m_items.isEmpty())
        emit dataChanged(index(0), index(count() - 1), { BacktimeRole });
    emit timingChanged();
}

bool RundownModel::setStartTime(const QString &text)
{
    const QTime t = TimeUtil::parseClock(text);
    if (!t.isValid())
        return false;
    if (t != m_start) {
        qCInfo(lcAction).noquote() << "Show start:" << TimeUtil::formatClock(m_start) << "->" << TimeUtil::formatClock(t);
        m_start = t;
        timingsChanged();
        setModified(true);
    }
    return true;
}

bool RundownModel::setEndTime(const QString &text)
{
    const QTime t = TimeUtil::parseClock(text);
    if (!t.isValid())
        return false;
    if (t != m_end) {
        qCInfo(lcAction).noquote() << "Show end:" << TimeUtil::formatClock(m_end) << "->" << TimeUtil::formatClock(t);
        m_end = t;
        timingsChanged();
        setModified(true);
    }
    return true;
}

// ----------------------------------------------------------------- editing

int RundownModel::appendItem()
{
    const int row = count();
    beginInsertRows(QModelIndex(), row, row);
    m_items.append(makeItem(QString::number(row + 1)));
    endInsertRows();
    qCInfo(lcAction).noquote() << "Add item" << row + 1;
    emit countChanged();
    timingsChanged();
    setModified(true);
    return row;
}

int RundownModel::insertItem(int row)
{
    row = qBound(0, row, count());
    beginInsertRows(QModelIndex(), row, row);
    m_items.insert(row, makeItem(QString()));
    endInsertRows();
    qCInfo(lcAction).noquote() << "Insert item" << row + 1;
    emit countChanged();
    timingsChanged();
    setModified(true);
    return row;
}

bool RundownModel::removeItem(int row)
{
    if (row < 0 || row >= count())
        return false;
    const ShowItem &gone = m_items.at(row);
    qCInfo(lcAction).noquote() << QStringLiteral("Delete item %1 (#%2 %3, %4)")
                                      .arg(row + 1)
                                      .arg(gone.number, quoted(gone.description), TimeUtil::formatLength(gone.seconds));
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
    timingsChanged();
    setModified(true);
    return true;
}

bool RundownModel::moveItem(int from, int to)
{
    if (from < 0 || from >= count() || to < 0 || to >= count() || from == to)
        return false;
    // Qt's destination index is "insert before", so moving down needs +1.
    if (!beginMoveRows(QModelIndex(), from, from, QModelIndex(), to > from ? to + 1 : to))
        return false;
    qCInfo(lcAction).noquote() << "Move item" << from + 1 << quoted(m_items.at(from).description) << "to" << to + 1;
    m_items.move(from, to);
    endMoveRows();
    timingsChanged();
    setModified(true);
    return true;
}

void RundownModel::renumber()
{
    if (m_items.isEmpty())
        return;
    qCInfo(lcAction) << "Renumber items";
    for (int i = 0; i < m_items.size(); ++i)
        m_items[i].number = QString::number(i + 1);
    emit dataChanged(index(0), index(count() - 1), { NumberRole });
    setModified(true);
}

bool RundownModel::setNumber(int row, const QString &number)
{
    return setData(index(row), number, NumberRole);
}

bool RundownModel::setDescription(int row, const QString &description)
{
    return setData(index(row), description, DescriptionRole);
}

bool RundownModel::setLengthText(int row, const QString &length)
{
    return setData(index(row), length, LengthTextRole);
}

bool RundownModel::setBigTimer(int row, bool enabled)
{
    return setData(index(row), enabled, BigTimerRole);
}

// ------------------------------------------------------------------- files

QString RundownModel::fileName() const
{
    return m_filePath.isEmpty() ? tr("Untitled") : QFileInfo(m_filePath).fileName();
}

void RundownModel::newShow()
{
    qCInfo(lcAction) << "New rundown";
    beginResetModel();
    m_items = { makeItem(QStringLiteral("1")) };
    m_start = kDefaultStart;
    m_end = kDefaultEnd;
    endResetModel();
    emit countChanged();
    emit timingChanged();
    setFilePath(QString());
    setModified(false);
}

bool RundownModel::load(const QUrl &url)
{
    return loadFile(pathFromUrl(url));
}

bool RundownModel::loadFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(tr("Cannot open %1: %2").arg(QDir::toNativeSeparators(path), file.errorString()));
        return false;
    }

    QXmlStreamReader xml(&file);
    QList<ShowItem> items;
    QTime start = kDefaultStart;
    QTime end = kDefaultEnd;
    int version = 1;

    if (xml.readNextStartElement()) {
        if (xml.name() != QLatin1String("show")) {
            xml.raiseError(tr("Not a rundown file (expected a <show> root element)."));
        } else {
            const QXmlStreamAttributes showAttrs = xml.attributes();
            version = showAttrs.hasAttribute(QLatin1String("version"))
                      ? showAttrs.value(QLatin1String("version")).toInt() : 1;
            const QTime s = TimeUtil::parseClock(showAttrs.value(QLatin1String("start")).toString());
            const QTime e = TimeUtil::parseClock(showAttrs.value(QLatin1String("end")).toString());
            if (s.isValid())
                start = s;
            if (e.isValid())
                end = e;

            while (xml.readNextStartElement()) {
                if (xml.name() == QLatin1String("item")) {
                    const QXmlStreamAttributes a = xml.attributes();
                    ShowItem it;
                    it.number = a.value(QLatin1String("number")).toString();
                    it.seconds = qMax(0, TimeUtil::parseDuration(a.value(QLatin1String("length")).toString()));
                    const QString big = a.value(QLatin1String("bigTimer")).toString().trimmed().toLower();
                    it.bigTimer = big == QLatin1String("true") || big == QLatin1String("1")
                                  || big == QLatin1String("yes");
                    it.description = xml.readElementText(QXmlStreamReader::SkipChildElements).trimmed();
                    items.append(it);
                } else {
                    xml.skipCurrentElement();
                }
            }
        }
    }

    if (xml.hasError()) {
        setError(tr("Could not read %1 (line %2): %3")
                     .arg(QDir::toNativeSeparators(path))
                     .arg(xml.lineNumber())
                     .arg(xml.errorString()));
        return false;
    }

    beginResetModel();
    m_items = items;
    m_start = start;
    m_end = end;
    endResetModel();
    emit countChanged();
    emit timingChanged();
    setFilePath(path);
    setModified(false);
    m_loadWarning = version > FormatVersion
        ? tr("%1 was saved by a newer version of Backtimer (file format %2; this version reads %3). "
             "Anything this version doesn't know about will be lost if you save it.")
              .arg(QFileInfo(path).fileName()).arg(version).arg(FormatVersion)
        : QString();
    if (!m_loadWarning.isEmpty())
        qCWarning(lcApp).noquote() << m_loadWarning;
    emit lastErrorChanged();
    qCInfo(lcAction).noquote() << "Open" << QDir::toNativeSeparators(path) << "-" << m_items.size() << "items,"
                               << startTimeText() << "to" << endTimeText();
    return true;
}

bool RundownModel::save()
{
    if (!hasFile()) {
        setError(tr("No file name set; use Save As."));
        return false;
    }
    return writeFile(m_filePath);
}

bool RundownModel::saveAs(const QUrl &url)
{
    QString path = pathFromUrl(url);
    if (QFileInfo(path).suffix().isEmpty())
        path += QStringLiteral(".rundown");
    if (!writeFile(path))
        return false;
    setFilePath(path);
    return true;
}

bool RundownModel::writeFile(const QString &path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(tr("Cannot write %1: %2").arg(QDir::toNativeSeparators(path), file.errorString()));
        return false;
    }

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("show"));
    xml.writeAttribute(QStringLiteral("version"), QString::number(FormatVersion));
    xml.writeAttribute(QStringLiteral("start"), startTimeText());
    xml.writeAttribute(QStringLiteral("end"), endTimeText());
    for (const ShowItem &it : std::as_const(m_items)) {
        xml.writeStartElement(QStringLiteral("item"));
        xml.writeAttribute(QStringLiteral("number"), it.number);
        xml.writeAttribute(QStringLiteral("length"), TimeUtil::formatLength(it.seconds));
        xml.writeAttribute(QStringLiteral("bigTimer"), it.bigTimer ? QStringLiteral("true")
                                                                   : QStringLiteral("false"));
        xml.writeCharacters(it.description);
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEndDocument();

    if (xml.hasError() || !file.commit()) {
        setError(tr("Failed to save %1: %2").arg(QDir::toNativeSeparators(path), file.errorString()));
        return false;
    }
    setModified(false);
    qCInfo(lcAction).noquote() << "Save" << QDir::toNativeSeparators(path);
    return true;
}

void RundownModel::setModified(bool modified)
{
    if (m_modified == modified)
        return;
    m_modified = modified;
    emit modifiedChanged();
}

void RundownModel::setFilePath(const QString &path)
{
    if (m_filePath == path)
        return;
    m_filePath = path;
    emit fileChanged();
}

void RundownModel::setError(const QString &message)
{
    qCWarning(lcApp).noquote() << message;
    m_lastError = message;
    emit lastErrorChanged();
}
