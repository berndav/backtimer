#include <QRandomGenerator>
#include <QTest>

#include <cmath>
#include <vector>

#include "ltcdecoder.h"
#include "mtcparser.h"

using Timecode::Label;

namespace {

// ------------------------------------------------------------- LTC encoder

std::vector<int> ltcBits(const Label &l, bool drop)
{
    std::vector<int> bits(80, 0);
    const auto put = [&bits](int first, int count, int value) {
        for (int i = 0; i < count; ++i)
            bits[first + i] = (value >> i) & 1;
    };
    put(0, 4, l.frames % 10);
    put(8, 2, l.frames / 10);
    bits[10] = drop ? 1 : 0;
    put(16, 4, l.seconds % 10);
    put(24, 3, l.seconds / 10);
    put(32, 4, l.minutes % 10);
    put(40, 3, l.minutes / 10);
    put(48, 4, l.hours % 10);
    put(56, 2, l.hours / 10);
    static const int sync[16] = {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1};
    for (int i = 0; i < 16; ++i)
        bits[64 + i] = sync[i];
    return bits;
}

struct LtcSignal {
    std::vector<float> samples;
    std::vector<double> frameStarts; // in samples
};

// Biphase-mark LTC for `count` frames from `start`. Options make it harder:
// amplitude, inverted polarity, a one-pole low-pass (slow edges) and noise.
LtcSignal makeLtc(Label start, int nominal, bool drop, double fps, int count, int rate,
                  float amplitude = 0.5f, bool invert = false, double lowpassHz = 0, float noise = 0)
{
    LtcSignal sig;
    const double samplesPerBit = rate / (fps * 80);
    const qint64 first = Timecode::toFrameCount(start, nominal, drop);
    std::vector<double> edges; // transition times in samples
    double t = samplesPerBit * 3; // a little lead-in
    for (int f = 0; f < count; ++f) {
        sig.frameStarts.push_back(t);
        const auto bits = ltcBits(Timecode::fromFrameCount(first + f, nominal, drop), drop);
        for (int b : bits) {
            edges.push_back(t);
            if (b)
                edges.push_back(t + samplesPerBit / 2);
            t += samplesPerBit;
        }
    }
    edges.push_back(t);
    const qint64 total = qint64(t + samplesPerBit * 3);
    sig.samples.resize(size_t(total));
    float level = invert ? -1.f : 1.f;
    size_t e = 0;
    double filtered = 0;
    const double alpha = lowpassHz > 0 ? 1 - std::exp(-2 * M_PI * lowpassHz / rate) : 1;
    auto *rng = QRandomGenerator::global();
    for (qint64 n = 0; n < total; ++n) {
        while (e < edges.size() && edges[e] <= n) {
            level = -level;
            ++e;
        }
        filtered += alpha * (level - filtered);
        const float r = noise > 0 ? float(rng->generateDouble() * 2 - 1) * noise : 0.f;
        sig.samples[size_t(n)] = float(filtered) * amplitude + r;
    }
    return sig;
}

QList<LtcDecoder::Frame> decodeAll(const LtcSignal &sig, int rate, int block = 512)
{
    LtcDecoder decoder(rate);
    QList<LtcDecoder::Frame> out;
    for (size_t i = 0; i < sig.samples.size(); i += size_t(block)) {
        const qsizetype n = qsizetype(qMin(size_t(block), sig.samples.size() - i));
        decoder.process(sig.samples.data() + i, n, out);
    }
    return out;
}

// ------------------------------------------------------------- MTC encoder

void appendQuarterFrames(std::vector<quint8> &bytes, const Label &l, int rateCode)
{
    const int values[8] = {
        l.frames & 0x0F, l.frames >> 4,
        l.seconds & 0x0F, l.seconds >> 4,
        l.minutes & 0x0F, l.minutes >> 4,
        l.hours & 0x0F, (l.hours >> 4) | (rateCode << 1),
    };
    for (int piece = 0; piece < 8; ++piece) {
        bytes.push_back(0xF1);
        bytes.push_back(quint8((piece << 4) | values[piece]));
    }
}

QList<MtcParser::Frame> parseAll(const std::vector<quint8> &bytes)
{
    MtcParser parser;
    QList<MtcParser::Frame> out;
    for (quint8 b : bytes) {
        MtcParser::Frame f;
        if (parser.feed(b, &f))
            out.append(f);
    }
    return out;
}

} // namespace

class TstTcInputs : public QObject
{
    Q_OBJECT

private slots:
    void ltcDecodes_data()
    {
        QTest::addColumn<int>("nominal");
        QTest::addColumn<bool>("drop");
        QTest::addColumn<double>("fps");
        QTest::addColumn<int>("rate");
        QTest::addColumn<float>("amplitude");
        QTest::addColumn<bool>("invert");
        QTest::addColumn<double>("lowpass");
        QTest::addColumn<float>("noise");

        QTest::newRow("25 clean 48k") << 25 << false << 25.0 << 48000 << 0.5f << false << 0.0 << 0.f;
        QTest::newRow("24 quiet 48k") << 24 << false << 24.0 << 48000 << 0.03f << false << 0.0 << 0.f;
        QTest::newRow("23.976 44.1k") << 24 << false << 24000.0 / 1001 << 44100 << 0.5f << false << 0.0 << 0.f;
        QTest::newRow("29.97 DF inverted, slow edges, noise")
            << 30 << true << 30000.0 / 1001 << 44100 << 0.4f << true << 6000.0 << 0.05f;
        QTest::newRow("30 NDF 96k noisy") << 30 << false << 30.0 << 96000 << 0.8f << false << 8000.0 << 0.15f;
    }

    void ltcDecodes()
    {
        QFETCH(int, nominal);
        QFETCH(bool, drop);
        QFETCH(double, fps);
        QFETCH(int, rate);
        QFETCH(float, amplitude);
        QFETCH(bool, invert);
        QFETCH(double, lowpass);
        QFETCH(float, noise);

        // Across a dropped minute for DF.
        const Label start{10, 0, 59, 20};
        const int count = 60;
        const LtcSignal sig = makeLtc(start, nominal, drop, fps, count, rate, amplitude, invert, lowpass, noise);
        const auto frames = decodeAll(sig, rate);

        // The first frame or so is spent finding bit sync; the rest must all decode.
        QVERIFY2(frames.size() >= count - 2, qPrintable(QString::number(frames.size())));
        const qint64 firstCount = Timecode::toFrameCount(start, nominal, drop);
        const qint64 decodedFirst = Timecode::toFrameCount(frames.first().label, nominal, drop);
        const int offset = int(decodedFirst - firstCount);
        QVERIFY(offset >= 0 && offset <= 2);
        for (int i = 0; i < frames.size(); ++i) {
            const auto &f = frames.at(i);
            QCOMPARE(f.label, Timecode::fromFrameCount(firstCount + offset + i, nominal, drop));
            QCOMPARE(f.dropFlag, drop);
            // Start time within a twentieth of a frame.
            const double expected = sig.frameStarts[size_t(offset + i)];
            QVERIFY2(std::fabs(f.startSample - expected) < rate / fps / 20,
                     qPrintable(QStringLiteral("frame %1: %2 vs %3").arg(i).arg(f.startSample).arg(expected)));
        }
    }

    void ltcRecoversAfterDropout()
    {
        const int rate = 48000;
        LtcSignal a = makeLtc({1, 0, 0, 0}, 25, false, 25, 25, rate);
        const LtcSignal b = makeLtc({1, 0, 5, 0}, 25, false, 25, 25, rate);
        a.samples.insert(a.samples.end(), rate / 2, 0.f); // half a second of silence
        a.samples.insert(a.samples.end(), b.samples.begin(), b.samples.end());
        const auto frames = decodeAll(a, rate);
        QVERIFY(frames.size() >= 46);
        QCOMPARE(frames.last().label, (Label{1, 0, 5, 24}));
    }

    void ltcIgnoresSilenceAndHum()
    {
        const int rate = 48000;
        std::vector<float> hum(static_cast<size_t>(rate));
        for (size_t i = 0; i < hum.size(); ++i)
            hum[i] = 0.3f * float(std::sin(2 * M_PI * 50 * double(i) / rate));
        LtcDecoder decoder(rate);
        QList<LtcDecoder::Frame> out;
        decoder.process(hum.data(), qsizetype(hum.size()), out);
        QVERIFY(out.isEmpty());
    }

    void mtcQuarterFrames_data()
    {
        QTest::addColumn<int>("rateCode");
        QTest::addColumn<int>("nominal");
        QTest::addColumn<bool>("drop");
        QTest::newRow("24") << 0 << 24 << false;
        QTest::newRow("25") << 1 << 25 << false;
        QTest::newRow("29.97 DF") << 2 << 30 << true;
        QTest::newRow("30") << 3 << 30 << false;
    }

    void mtcQuarterFrames()
    {
        QFETCH(int, rateCode);
        QFETCH(int, nominal);
        QFETCH(bool, drop);

        // Two seconds across a (dropped) minute boundary. Quarter frames always
        // start on an even frame count.
        const qint64 first = Timecode::toFrameCount({2, 0, 59, 10}, nominal, drop);
        std::vector<quint8> bytes;
        for (qint64 n = first; n < first + 2 * nominal; n += 2) {
            appendQuarterFrames(bytes, Timecode::fromFrameCount(n, nominal, drop), rateCode);
            bytes.push_back(0xF8); // a clock tick in the middle changes nothing
        }
        const auto frames = parseAll(bytes);

        // First report after the first full cycle: frame first+2; then every frame.
        QCOMPARE(frames.size(), 2 * nominal - 1);
        for (int i = 0; i < frames.size(); ++i) {
            QCOMPARE(frames.at(i).label, Timecode::fromFrameCount(first + 2 + i, nominal, drop));
            QCOMPARE(frames.at(i).nominal, nominal);
            QCOMPARE(frames.at(i).drop, drop);
        }
    }

    void mtcFullFrame()
    {
        // 25 fps (rate 1 in bits 5-6 of hours), 13:14:15:16
        const std::vector<quint8> bytes = {0xF0, 0x7F, 0x7F, 0x01, 0x01, quint8((1 << 5) | 13), 14, 15, 16, 0xF7};
        const auto frames = parseAll(bytes);
        QCOMPARE(frames.size(), 1);
        QCOMPARE(frames.first().label, (Label{13, 14, 15, 16}));
        QCOMPARE(frames.first().nominal, 25);
    }

    void mtcIgnoresOutOfOrder()
    {
        std::vector<quint8> bytes;
        appendQuarterFrames(bytes, {1, 0, 0, 0}, 1);
        std::swap(bytes[5], bytes[7]); // pieces 2 and 3 swapped
        QVERIFY(parseAll(bytes).isEmpty());
    }
};

QTEST_APPLESS_MAIN(TstTcInputs)
#include "tst_tcinputs.moc"
