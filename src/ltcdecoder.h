#pragma once

#include <QList>

#include "timecode.h"

// Decodes SMPTE linear timecode (LTC) from mono audio samples.
//
// LTC is biphase-mark coded at 80 bits per frame: the level flips at every bit
// boundary, and a 1 has an extra flip mid-bit. So the gaps between flips are
// either one bit period (a 0) or two half periods in a row (a 1). Polarity
// doesn't matter. Each frame ends with the sync word 0011 1111 1111 1101.
//
// Edges are found with hysteresis around zero, scaled to a decaying peak level,
// so the decoder copes with any input gain and some noise. The bit period
// adapts, which covers 24 to 30 fps and modest varispeed.
class LtcDecoder
{
public:
    struct Frame {
        Timecode::Label label;
        bool dropFlag = false;
        qint64 startSample = 0; // sample index where the frame's first bit began
    };

    explicit LtcDecoder(int sampleRate);

    // Decodes a block of mono samples (any level, ideally -1..1); appends any
    // complete frames to `out`. Sample indices count from the first sample ever
    // passed in (or since reset()).
    void process(const float *samples, qsizetype count, QList<Frame> &out);
    void reset();

    qint64 samplesProcessed() const { return m_sampleIndex; }
    int sampleRate() const { return m_rate; }

private:
    void onEdge(qint64 at, QList<Frame> &out);
    void pushBit(int bit, qint64 at, QList<Frame> &out);
    void tryFrame(qint64 endSample, QList<Frame> &out);

    int m_rate;
    double m_decay;          // peak-follower decay per sample
    double m_minPeriod;      // bit period bounds (samples)
    double m_maxPeriod;

    qint64 m_sampleIndex = 0;
    float m_peak = 0;
    bool m_high = false;
    bool m_haveEdge = false;
    qint64 m_lastEdge = 0;
    double m_bitPeriod = 0;  // adaptive estimate, samples per bit
    bool m_halfPending = false;

    quint8 m_bits[80] = {};  // last 80 bits, oldest first
    int m_validBits = 0;     // how many of them were decoded without a break
};
