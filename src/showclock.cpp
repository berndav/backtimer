#include "showclock.h"
#include "timeutil.h"

ShowClock::ShowClock(QObject *parent)
    : QObject(parent)
    , m_now(QDateTime::currentDateTime())
{
    m_ticker.setInterval(100);
    m_ticker.setTimerType(Qt::PreciseTimer);
    connect(&m_ticker, &QTimer::timeout, this, &ShowClock::onTick);
    m_ticker.start();
}

void ShowClock::setRundown(RundownModel *rundown)
{
    if (m_rundown == rundown)
        return;
    if (m_rundown)
        disconnect(m_rundown, nullptr, this, nullptr);
    stop();
    m_rundown = rundown;

    if (m_rundown) {
        connect(m_rundown, &QAbstractItemModel::rowsAboutToBeRemoved, this,
                [this](const QModelIndex &, int first, int last) {
                    const int row = currentIndex();
                    m_removedRow = (row >= first && row <= last) ? first : -1;
                });
        connect(m_rundown, &QAbstractItemModel::rowsRemoved, this,
                [this](const QModelIndex &, int, int) {
                    if (m_removedRow >= 0) {
                        // The on-air item was deleted: carry on with whatever is now in its place.
                        const int row = m_removedRow;
                        m_removedRow = -1;
                        if (m_running && row < m_rundown->count())
                            setCurrentRow(row);
                        else
                            stop();
                    }
                    emitCurrent();
                });
        connect(m_rundown, &QAbstractItemModel::rowsInserted, this, &ShowClock::emitCurrent);
        connect(m_rundown, &QAbstractItemModel::rowsMoved, this, &ShowClock::emitCurrent);
        connect(m_rundown, &QAbstractItemModel::dataChanged, this, &ShowClock::currentItemChanged);
        connect(m_rundown, &QAbstractItemModel::modelAboutToBeReset, this, &ShowClock::stop);
    }
    emit rundownChanged();
    emitCurrent();
}

// ------------------------------------------------------------ transport

void ShowClock::start(int fromRow)
{
    if (!m_rundown || m_rundown->count() == 0)
        return;
    setCurrentRow(qBound(0, fromRow, m_rundown->count() - 1));
    setRunning(true);
    onTick();
}

void ShowClock::stop()
{
    m_current = QPersistentModelIndex();
    setRunning(false);
    emitCurrent();
    onTick();
}

void ShowClock::toggle(int fromRow)
{
    if (m_running)
        stop();
    else
        start(fromRow < 0 ? 0 : fromRow);
}

void ShowClock::next()
{
    if (!m_running || !m_rundown)
        return;
    const int row = currentIndex() + 1;
    if (row < m_rundown->count())
        setCurrentRow(row);
    else
        stop(); // past the last item: show is over
    onTick();
}

void ShowClock::backup()
{
    if (!m_running || !m_rundown)
        return;
    setCurrentRow(qMax(0, currentIndex() - 1));
    onTick();
}

void ShowClock::setCurrentRow(int row)
{
    m_current = QPersistentModelIndex(m_rundown->index(row, 0));
    m_itemTimer.restart();
    emitCurrent();
}

void ShowClock::setRunning(bool running)
{
    if (m_running == running)
        return;
    m_running = running;
    emit runningChanged();
}

void ShowClock::emitCurrent()
{
    emit currentIndexChanged();
    emit currentItemChanged();
}

void ShowClock::onTick()
{
    m_now = QDateTime::currentDateTime();
    emit ticked();
}

// ---------------------------------------------------------- item access

const ShowItem *ShowClock::itemAt(int row) const
{
    if (!m_rundown || row < 0 || row >= m_rundown->count())
        return nullptr;
    return &m_rundown->item(row);
}

QString ShowClock::currentNumber() const
{
    const ShowItem *it = itemAt(currentIndex());
    return it ? it->number : QString();
}

QString ShowClock::currentDescription() const
{
    const ShowItem *it = itemAt(currentIndex());
    return it ? it->description : QString();
}

QString ShowClock::currentLengthText() const
{
    const ShowItem *it = itemAt(currentIndex());
    return it ? TimeUtil::formatLength(it->seconds) : QString();
}

bool ShowClock::currentBigTimer() const
{
    const ShowItem *it = itemAt(currentIndex());
    return it && it->bigTimer;
}

bool ShowClock::hasNext() const
{
    return m_running && itemAt(currentIndex() + 1) != nullptr;
}

QString ShowClock::nextNumber() const
{
    const ShowItem *it = m_running ? itemAt(currentIndex() + 1) : nullptr;
    return it ? it->number : QString();
}

QString ShowClock::nextDescription() const
{
    const ShowItem *it = m_running ? itemAt(currentIndex() + 1) : nullptr;
    return it ? it->description : QString();
}

QString ShowClock::nextLengthText() const
{
    const ShowItem *it = m_running ? itemAt(currentIndex() + 1) : nullptr;
    return it ? TimeUtil::formatLength(it->seconds) : QString();
}

// --------------------------------------------------------------- timing

QString ShowClock::timeOfDay() const
{
    return TimeUtil::formatClock(m_now.time());
}

qint64 ShowClock::remainingMs() const
{
    if (!m_running)
        return 0;
    const ShowItem *it = itemAt(currentIndex());
    if (!it)
        return 0;
    return qint64(it->seconds) * 1000 - m_itemTimer.elapsed();
}

QString ShowClock::remainingText() const
{
    if (!m_running)
        return QString();
    const qint64 ms = remainingMs();
    if (ms >= 0)
        return TimeUtil::formatLength((ms + 999) / 1000); // count down: 00:00 only when truly done
    return QStringLiteral("+") + TimeUtil::formatLength(-ms / 1000); // overrun counts up
}

bool ShowClock::isOverrun() const
{
    return m_running && remainingMs() < 0;
}

// Positive pad = show is under (spare time to fill); negative = over.
int ShowClock::padSeconds() const
{
    if (!m_rundown)
        return 0;
    if (!m_running)
        return m_rundown->plannedPadSeconds();
    return int(projectedEnd().secsTo(showEnd()));
}

QString ShowClock::padText() const
{
    return TimeUtil::formatSpan(padSeconds(), true);
}

QString ShowClock::projectedEndText() const
{
    return m_rundown ? TimeUtil::formatClock(projectedEnd().time()) : QString();
}

QDateTime ShowClock::projectedEnd() const
{
    if (!m_running) {
        return QDateTime(m_now.date(), m_rundown->startTime()).addSecs(m_rundown->totalSeconds());
    }
    const qint64 remaining = qMax<qint64>(0, remainingMs());
    return m_now.addMSecs(remaining).addSecs(m_rundown->secondsFrom(currentIndex() + 1));
}

// The planned end as a full date/time nearest to now (handles shows that cross midnight).
QDateTime ShowClock::showEnd() const
{
    QDateTime end(m_now.date(), m_rundown->endTime());
    const qint64 diff = m_now.secsTo(end);
    if (diff < -12 * 3600)
        end = end.addDays(1);
    else if (diff > 12 * 3600)
        end = end.addDays(-1);
    return end;
}

// Works out which show occurrence matters now. If now is inside one (yesterday's,
// today's or tomorrow's, so shows crossing midnight work), count down to its end.
// Otherwise use the occurrence whose start is nearest to now: count down to it if
// it is still ahead. If it has already finished, count up from its end while the
// rundown is still running, or show nothing once it has stopped.
ShowClock::TimeToMode ShowClock::timeTo(QDateTime *target) const
{
    if (!m_rundown)
        return NoTimeTo;
    const QTime startTime = m_rundown->startTime();
    QTime endTime = m_rundown->endTime();
    qint64 slot = startTime.secsTo(endTime);
    if (slot <= 0)
        slot += 24 * 3600; // end at or before start: crosses midnight

    QDateTime nearest;
    for (int day = -1; day <= 1; ++day) {
        const QDateTime start(m_now.date().addDays(day), startTime);
        const QDateTime end = start.addSecs(slot);
        if (m_now >= start && m_now < end) {
            *target = end;
            return TimeToEnd;
        }
        if (!nearest.isValid() || qAbs(m_now.msecsTo(start)) < qAbs(m_now.msecsTo(nearest)))
            nearest = start;
    }
    if (nearest > m_now) {
        *target = nearest;
        return TimeToShow;
    }
    if (m_running) {
        *target = nearest.addSecs(slot);
        return TimePastEnd;
    }
    return NoTimeTo;
}

ShowClock::TimeToMode ShowClock::timeToMode() const
{
    QDateTime target;
    return timeTo(&target);
}

QString ShowClock::timeToText() const
{
    QDateTime target;
    const TimeToMode mode = timeTo(&target);
    if (mode == NoTimeTo)
        return QString();
    if (mode == TimePastEnd) // counts up, no sign, like an item overrun
        return TimeUtil::formatSpan(target.msecsTo(m_now) / 1000);
    const qint64 ms = m_now.msecsTo(target);
    return TimeUtil::formatSpan((ms + 999) / 1000); // round up, like the item countdown
}
