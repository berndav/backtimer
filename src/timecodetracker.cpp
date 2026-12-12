#include "timecodetracker.h"

#include <QtGlobal>

namespace {

int secondsOfDay(const Timecode::Label &l)
{
    return l.hours * 3600 + l.minutes * 60 + l.seconds;
}

} // namespace

void TimecodeTracker::reset()
{
    *this = TimecodeTracker();
}

TimecodeTracker::Changes TimecodeTracker::feed(const Timecode::Label &label, bool dropFlag, qint64 nowNs)
{
    Changes changes;
    detectRate(label, dropFlag, changes);
    if (m_nominal == 0)
        return changes; // can't count frames until the rate is known

    if (m_drop != dropFlag) {
        m_drop = dropFlag;
        m_lastCount = -1; // counts change meaning
        m_anchorValid = false;
        changes.rate = true;
    }
    if (!Timecode::isValid(label, m_nominal, m_drop))
        return changes;

    const qint64 perDay = Timecode::framesPerDay(m_nominal, m_drop);
    const qint64 count = Timecode::toFrameCount(label, m_nominal, m_drop);
    if (m_lastCount >= 0 && count == (m_lastCount + 1) % perDay) {
        ++m_sequential;
    } else {
        m_sequential = 1;
        m_anchorValid = false;
    }
    m_lastCount = count;
    if (m_sequential < FramesToLock)
        return changes; // out-of-sequence frames don't count as signal

    m_lastNs = nowNs;
    if (m_status != Locked) {
        m_status = Locked;
        changes.status = true;
        changes.jumped = true;
    }
    m_haveRef = true;
    m_refCount = count;
    m_refNs = nowNs;

    // Measure the real speed over a long continuous run (not needed for drop-frame).
    if (!m_anchorValid) {
        m_anchorValid = true;
        m_anchorCount = count;
        m_anchorNs = nowNs;
    } else if (!dropFrame() && nowNs - m_anchorNs >= PulldownWindowNs) {
        const qint64 frames = (count - m_anchorCount + perDay) % perDay;
        const double fps = frames * 1e9 / double(nowNs - m_anchorNs);
        // 1000/1001 is 0.1 % slow: split the difference at 0.05 %.
        const bool pulldown = fps < m_nominal * (1.0 - 0.0005);
        if (pulldown != m_pulldown) {
            m_pulldown = pulldown;
            changes.rate = true;
        }
    }
    return changes;
}

// The nominal rate is the frame count of a complete second: one whose first
// frame (00, or 02 at a dropped minute) and following frames were all seen.
void TimecodeTracker::detectRate(const Timecode::Label &label, bool dropFlag, Changes &changes)
{
    if (m_havePrev) {
        const bool sameSecond = secondsOfDay(label) == secondsOfDay(m_prev);
        const bool nextSecond = secondsOfDay(label) == (secondsOfDay(m_prev) + 1) % 86400;
        if (sameSecond && label.frames == m_prev.frames + 1) {
            m_secondMax = qMax(m_secondMax, label.frames);
        } else if (nextSecond && (label.frames == 0 || (dropFlag && label.frames == 2))) {
            if (m_secondComplete) {
                const int frames = m_secondMax + 1;
                const int nominal = frames >= 30 ? 30 : frames >= 25 ? 25 : frames >= 24 ? 24 : 0;
                if (nominal != 0 && nominal != m_nominal) {
                    m_nominal = nominal;
                    m_lastCount = -1;
                    m_sequential = 0;
                    m_anchorValid = false;
                    m_pulldown = false;
                    changes.rate = true;
                }
            }
            m_secondComplete = true;
            m_secondMax = label.frames;
        } else {
            m_secondComplete = false; // a break: wait for the next clean second
            m_secondMax = label.frames;
        }
    } else {
        m_secondComplete = label.frames == 0;
        m_secondMax = label.frames;
    }
    m_prev = label;
    m_havePrev = true;

    // A frame number the current rate can't have: detect again.
    if (m_nominal != 0 && label.frames >= m_nominal) {
        m_nominal = 0;
        m_lastCount = -1;
        m_sequential = 0;
        changes.rate = true;
    }
}

TimecodeTracker::Changes TimecodeTracker::update(qint64 nowNs)
{
    Changes changes;
    if (m_status == Locked && nowNs - m_lastNs > LossTimeoutNs) {
        m_status = Freewheel;
        m_sequential = 0;
        changes.status = true;
    }
    return changes;
}

qint64 TimecodeTracker::estimateCount(qint64 nowNs, double *fraction) const
{
    const double frames = qMax<qint64>(0, nowNs - m_refNs) * realFps() / 1e9;
    const qint64 whole = qint64(frames);
    if (fraction)
        *fraction = frames - double(whole);
    return m_refCount + whole;
}

Timecode::Label TimecodeTracker::labelAt(qint64 nowNs) const
{
    return Timecode::fromFrameCount(estimateCount(nowNs, nullptr), m_nominal, m_drop);
}

qint64 TimecodeTracker::timeOfDayMsAt(qint64 nowNs) const
{
    double fraction = 0;
    const Timecode::Label l =
        Timecode::fromFrameCount(estimateCount(nowNs, &fraction), m_nominal, m_drop);
    return qint64(secondsOfDay(l)) * 1000 + qint64((l.frames + fraction) * 1000.0 / m_nominal);
}
