#pragma once

#include "timecode.h"

// Follows a stream of decoded timecode frames and keeps a running estimate of
// the current timecode. Pure logic with explicit monotonic timestamps (ns), so
// it can be tested without real time passing. TimecodeReader wraps it for QML.
//
// - Frame rate: the highest frame number in a complete second gives the
//   nominal rate (24, 25 or 30). The drop-frame flag comes with each frame.
//   Over 10 s or more of continuous frames, the real speed tells 30 from
//   29.97 and 24 from 23.976 (pulldown); drop-frame always means 29.97.
// - Lock: 3 consecutive frames in sequence. Locked, the estimate follows
//   each frame and interpolates between them.
// - Loss: no frame for LossTimeoutNs. The estimate carries on (freewheel) at
//   the measured rate from the last good frame. When 3 consecutive frames
//   arrive again it jumps to the input and is locked again.
class TimecodeTracker
{
public:
    enum Status { NoSignal, Locked, Freewheel };

    static constexpr qint64 LossTimeoutNs = 300'000'000;
    static constexpr qint64 PulldownWindowNs = 10'000'000'000;
    static constexpr int FramesToLock = 3;

    // What changed in a call, so the wrapper knows which signals to emit.
    struct Changes {
        bool status = false;
        bool rate = false;
        bool jumped = false; // the estimate moved discontinuously (lock or relock)
    };

    Changes feed(const Timecode::Label &label, bool dropFlag, qint64 nowNs);
    Changes update(qint64 nowNs); // call regularly to notice loss
    void reset();

    Status status() const { return m_status; }
    bool hasTime() const { return m_haveRef; }
    int nominalRate() const { return m_nominal; }
    bool dropFrame() const { return Timecode::usesDrop(m_nominal, m_drop); }
    bool pulldown() const { return dropFrame() || m_pulldown; }
    double realFps() const { return m_nominal * (pulldown() ? 1000.0 / 1001.0 : 1.0); }

    // Estimated timecode now. Only meaningful when hasTime().
    Timecode::Label labelAt(qint64 nowNs) const;
    // Estimated time of day in ms since midnight, frames as fractions of a second.
    qint64 timeOfDayMsAt(qint64 nowNs) const;

private:
    void detectRate(const Timecode::Label &label, bool dropFlag, Changes &changes);
    qint64 estimateCount(qint64 nowNs, double *fraction) const;

    Status m_status = NoSignal;

    // Rate detection
    int m_nominal = 0; // 0 until detected
    bool m_drop = false;
    bool m_pulldown = false;
    Timecode::Label m_prev;
    bool m_havePrev = false;
    bool m_secondComplete = false; // saw the current second from its first frame
    int m_secondMax = 0;

    // Sequence and lock
    qint64 m_lastCount = -1;
    qint64 m_lastNs = 0;
    int m_sequential = 0;

    // Reference for the estimate: the last frame received while locked
    bool m_haveRef = false;
    qint64 m_refCount = 0;
    qint64 m_refNs = 0;

    // Speed measurement over a continuous run
    bool m_anchorValid = false;
    qint64 m_anchorCount = 0;
    qint64 m_anchorNs = 0;
};
