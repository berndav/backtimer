#include "ltcdecoder.h"

#include <QtGlobal>

#include <cmath>
#include <cstring>

namespace {

constexpr float MinPeak = 0.01f;       // about -40 dBFS: quieter than this is no signal
constexpr float Hysteresis = 0.25f;    // fraction of the peak level
constexpr double PeakHalfLife = 0.05;  // seconds

// LTC runs at 80 bits per frame: 1920 bit/s at 24 fps up to 2400 at 30.
constexpr double SlowestBitRate = 1920 * 0.92;
constexpr double FastestBitRate = 2400 * 1.08;
constexpr double StartBitRate = 2160;

// Sync word, bits 64..79 in transmission order.
constexpr quint8 Sync[16] = {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1};

} // namespace

LtcDecoder::LtcDecoder(int sampleRate)
    : m_rate(sampleRate)
    , m_decay(std::exp(-std::log(2.0) / (PeakHalfLife * sampleRate)))
    , m_minPeriod(sampleRate / FastestBitRate)
    , m_maxPeriod(sampleRate / SlowestBitRate)
{
    reset();
}

void LtcDecoder::reset()
{
    m_sampleIndex = 0;
    m_peak = 0;
    m_high = false;
    m_haveEdge = false;
    m_lastEdge = 0;
    m_bitPeriod = m_rate / StartBitRate;
    m_halfPending = false;
    std::memset(m_bits, 0, sizeof m_bits);
    m_validBits = 0;
}

void LtcDecoder::process(const float *samples, qsizetype count, QList<Frame> &out)
{
    for (qsizetype i = 0; i < count; ++i, ++m_sampleIndex) {
        const float x = samples[i];
        const float level = std::fabs(x);
        m_peak = qMax(level, float(m_peak * m_decay));
        if (m_peak < MinPeak) {
            m_haveEdge = false; // silence: start again when the signal returns
            m_halfPending = false;
            m_validBits = 0;
            continue;
        }
        const float threshold = m_peak * Hysteresis;
        if (!m_high && x > threshold) {
            m_high = true;
            onEdge(m_sampleIndex, out);
        } else if (m_high && x < -threshold) {
            m_high = false;
            onEdge(m_sampleIndex, out);
        }
    }
}

void LtcDecoder::onEdge(qint64 at, QList<Frame> &out)
{
    if (!m_haveEdge) {
        m_haveEdge = true;
        m_lastEdge = at;
        return;
    }
    const double interval = double(at - m_lastEdge);
    m_lastEdge = at;

    if (interval < m_bitPeriod * 0.25 || interval > m_bitPeriod * 1.6) {
        // Noise spike or a gap: lose bit sync and pick it up again.
        m_halfPending = false;
        m_validBits = 0;
        return;
    }
    if (interval < m_bitPeriod * 0.75) {
        // Half a bit: two in a row make a 1.
        m_bitPeriod = qBound(m_minPeriod, m_bitPeriod * 0.9 + interval * 2 * 0.1, m_maxPeriod);
        if (m_halfPending) {
            m_halfPending = false;
            pushBit(1, at, out);
        } else {
            m_halfPending = true;
        }
    } else {
        m_bitPeriod = qBound(m_minPeriod, m_bitPeriod * 0.9 + interval * 0.1, m_maxPeriod);
        if (m_halfPending) {
            // A whole period straight after a half: out of step, resync.
            m_halfPending = false;
            m_validBits = 0;
            return;
        }
        pushBit(0, at, out);
    }
}

void LtcDecoder::pushBit(int bit, qint64 at, QList<Frame> &out)
{
    std::memmove(m_bits, m_bits + 1, sizeof m_bits - 1);
    m_bits[79] = quint8(bit);
    if (m_validBits < 80)
        ++m_validBits;
    if (m_validBits == 80 && std::memcmp(m_bits + 64, Sync, sizeof Sync) == 0)
        tryFrame(at, out);
}

void LtcDecoder::tryFrame(qint64 endSample, QList<Frame> &out)
{
    const auto field = [this](int first, int count) {
        int v = 0;
        for (int i = 0; i < count; ++i)
            v |= m_bits[first + i] << i; // LSB first
        return v;
    };
    Frame f;
    f.label.frames = field(0, 4) + 10 * field(8, 2);
    f.label.seconds = field(16, 4) + 10 * field(24, 3);
    f.label.minutes = field(32, 4) + 10 * field(40, 3);
    f.label.hours = field(48, 4) + 10 * field(56, 2);
    f.dropFlag = m_bits[10] != 0;
    f.startSample = endSample - qint64(std::lround(80 * m_bitPeriod));

    // BCD digits out of range mean a corrupt frame.
    if (f.label.frames > 39 || f.label.seconds > 59 || f.label.minutes > 59 || f.label.hours > 23)
        return;
    out.append(f);
}
