#include "showclock.h"
#include "timeutil.h"

namespace {

QDateTime floorToSecond(const QDateTime &t)
{
    return t.addMSecs(-(t.time().msec()));
}

// Nearest whole second: at most half a second either way.
QDateTime roundToSecond(const QDateTime &t)
{
    return floorToSecond(t.addMSecs(500));
}

} // namespace

ShowClock::ShowClock(QObject *parent)
    : QObject(parent)
    , m_ntp(new NtpClient(this))
    , m_now(floorToSecond(sourceNow()))
{
    // A new NTP offset moves the time of day: realign the tick to the new second.
    connect(m_ntp, &NtpClient::offsetChanged, this, [this] { tick(true); });
    m_ticker.setSingleShot(true);
    m_ticker.setTimerType(Qt::PreciseTimer);
    connect(&m_ticker, &QTimer::timeout, this, &ShowClock::onTick);
    scheduleTick();
}

// The time-of-day source: the computer clock corrected by the NTP offset
// (0 until the first reply, or with no server). House timecode will plug in here.
QDateTime ShowClock::sourceNow() const
{
    return QDateTime::currentDateTime().addMSecs(m_ntp->offsetMs());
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
        // Lengths or start/end edited: show the effect now, not at the next second.
        connect(m_rundown, &RundownModel::timingChanged, this, [this] { tick(true); });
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
    tick(true);
}

void ShowClock::stop()
{
    m_current = QPersistentModelIndex();
    setRunning(false);
    emitCurrent();
    tick(true);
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
    tick(true);
}

void ShowClock::backup()
{
    if (!m_running || !m_rundown)
        return;
    setCurrentRow(qMax(0, currentIndex() - 1));
    tick(true);
}

void ShowClock::setCurrentRow(int row)
{
    m_current = QPersistentModelIndex(m_rundown->index(row, 0));
    m_itemStart = roundToSecond(sourceNow());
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

// Timer tick: only announce a change when the whole second has moved on.
void ShowClock::onTick()
{
    tick(false);
}

// Transport changes call this with force so the display updates at once.
void ShowClock::tick(bool force)
{
    const QDateTime now = floorToSecond(sourceNow());
    const bool changed = now != m_now;
    m_now = now;
    if (changed || force)
        emit ticked();
    scheduleTick();
}

// Fire just after the next second boundary. If the timer comes in early,
// onTick sees the same second, emits nothing and reschedules.
void ShowClock::scheduleTick()
{
    const int msec = sourceNow().time().msec();
    m_ticker.start(1000 - msec + 2);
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

// Whole seconds left on the on-air item: its length minus the whole seconds
// since its (snapped) start. Until the snapped start is reached (up to half a
// second after the press) the full length shows. Reaches 0 when time is up,
// then goes negative while overrunning.
int ShowClock::remainingSeconds() const
{
    if (!m_running)
        return 0;
    const ShowItem *it = itemAt(currentIndex());
    if (!it)
        return 0;
    const qint64 elapsed = qMax<qint64>(0, m_itemStart.secsTo(m_now));
    return int(it->seconds - elapsed);
}

QString ShowClock::remainingText() const
{
    if (!m_running)
        return QString();
    const int secs = remainingSeconds();
    if (secs >= 0)
        return TimeUtil::formatLength(secs); // counts down, holding 00:00 for its second
    return QStringLiteral("+") + TimeUtil::formatLength(-secs); // overrun counts up
}

bool ShowClock::isOverrun() const
{
    return m_running && remainingSeconds() < 0;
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
    // Before the snapped start is reached, count from the snapped start.
    const QDateTime from = qMax(m_now, m_itemStart);
    const int remaining = qMax(0, remainingSeconds());
    return from.addSecs(remaining + m_rundown->secondsFrom(currentIndex() + 1));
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
    // m_now and the targets are whole seconds, so these turn over with the time of day.
    if (mode == TimePastEnd) // counts up, no sign, like an item overrun
        return TimeUtil::formatSpan(target.secsTo(m_now));
    return TimeUtil::formatSpan(m_now.secsTo(target));
}
