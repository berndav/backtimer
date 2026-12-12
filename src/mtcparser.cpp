#include "mtcparser.h"

void MtcParser::reset()
{
    *this = MtcParser();
}

void MtcParser::decodeRate(int code, int *nominal, bool *drop)
{
    switch (code & 3) {
    case 0: *nominal = 24; *drop = false; break;
    case 1: *nominal = 25; *drop = false; break;
    case 2: *nominal = 30; *drop = true; break; // 29.97 drop-frame
    default: *nominal = 30; *drop = false; break;
    }
}

bool MtcParser::feed(quint8 byte, Frame *out)
{
    if (byte >= 0xF8)
        return false; // real-time messages can appear anywhere and change nothing

    if (byte & 0x80) { // status byte
        m_expectQfData = false;
        if (byte == 0xF7) {
            const bool was = m_inSysEx;
            m_inSysEx = false;
            return was && onSysEx(out);
        }
        m_inSysEx = byte == 0xF0;
        m_sysExLength = 0;
        m_expectQfData = byte == 0xF1;
        return false;
    }

    if (m_expectQfData) {
        m_expectQfData = false;
        return onQuarterFrame(byte, out);
    }
    if (m_inSysEx) {
        if (m_sysExLength < int(sizeof m_sysEx))
            m_sysEx[m_sysExLength] = byte;
        ++m_sysExLength;
    }
    return false;
}

bool MtcParser::onQuarterFrame(quint8 data, Frame *out)
{
    const int piece = (data >> 4) & 7;
    m_pieces[piece] = data & 0x0F;

    if (piece == 0)
        m_mask = 1;
    else if (piece == m_lastPiece + 1 && m_mask != 0)
        m_mask |= 1 << piece;
    else
        m_mask = 0; // out of order or running backwards: wait for piece 0
    m_lastPiece = piece;

    if (piece == 7 && m_mask == 0xFF) {
        Timecode::Label l;
        l.frames = m_pieces[0] | ((m_pieces[1] & 1) << 4);
        l.seconds = m_pieces[2] | ((m_pieces[3] & 3) << 4);
        l.minutes = m_pieces[4] | ((m_pieces[5] & 3) << 4);
        l.hours = m_pieces[6] | ((m_pieces[7] & 1) << 4);
        decodeRate(m_pieces[7] >> 1, &m_nominal, &m_drop);
        if (!Timecode::isValid(l, m_nominal, m_drop)) {
            m_haveCurrent = false;
            return false;
        }
        m_currentCount = Timecode::toFrameCount(l, m_nominal, m_drop) + 2;
        m_haveCurrent = true;
    } else if (piece == 3 && m_mask == 0x0F && m_haveCurrent) {
        ++m_currentCount;
    } else {
        if (m_mask == 0)
            m_haveCurrent = false;
        return false;
    }
    out->label = Timecode::fromFrameCount(m_currentCount, m_nominal, m_drop);
    out->nominal = m_nominal;
    out->drop = m_drop;
    return true;
}

// Full frame: 7F <device> 01 01 hh mm ss ff (between F0 and F7).
bool MtcParser::onSysEx(Frame *out)
{
    if (m_sysExLength != 8 || m_sysEx[0] != 0x7F || m_sysEx[2] != 0x01 || m_sysEx[3] != 0x01)
        return false;
    Timecode::Label l;
    l.hours = m_sysEx[4] & 0x1F;
    l.minutes = m_sysEx[5] & 0x3F;
    l.seconds = m_sysEx[6] & 0x3F;
    l.frames = m_sysEx[7] & 0x1F;
    decodeRate(m_sysEx[4] >> 5, &m_nominal, &m_drop);
    m_mask = 0;
    m_haveCurrent = false;
    if (!Timecode::isValid(l, m_nominal, m_drop))
        return false;
    out->label = l;
    out->nominal = m_nominal;
    out->drop = m_drop;
    return true;
}
