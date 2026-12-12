#pragma once

#include <QtGlobal>

#include "timecode.h"

// Parses MIDI timecode from a stream of MIDI 1.0 bytes.
//
// Quarter frames (F1 0n dd) carry the time in 8 pieces over two frames, plus
// the rate (24, 25, 29.97 drop, 30). The assembled time is the frame at which
// piece 0 arrived, so when piece 7 completes it the current frame is that
// time + 2. Another frame passes every 4 quarter frames, so a frame is
// reported at piece 7 and again at piece 3.
//
// Full-frame messages (F0 7F cc 01 01 hh mm ss ff F7) are sent when a source
// jumps or parks; they are reported as they are.
class MtcParser
{
public:
    struct Frame {
        Timecode::Label label;
        int nominal = 30;
        bool drop = false;
    };

    // Feeds one byte; returns true and fills `out` when a new frame is known.
    bool feed(quint8 byte, Frame *out);
    void reset();

private:
    bool onQuarterFrame(quint8 data, Frame *out);
    bool onSysEx(Frame *out);
    static void decodeRate(int code, int *nominal, bool *drop);

    // Quarter frames
    quint8 m_pieces[8] = {};
    int m_mask = 0;        // pieces received in order since piece 0
    int m_lastPiece = -1;
    bool m_haveCurrent = false;
    qint64 m_currentCount = 0;
    int m_nominal = 30;
    bool m_drop = false;

    // Byte stream
    bool m_expectQfData = false;
    bool m_inSysEx = false;
    quint8 m_sysEx[16] = {};
    int m_sysExLength = 0;
};
