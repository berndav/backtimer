#include "ajainput.h"

#include <ntv2card.h>
#include <ntv2devicefeatures.h>
#include <ntv2devicescanner.h>

#include <chrono>

namespace {

struct CardInfo {
    QString id;
    QString name;
    int sdiInputs = 0;
    int ltcInputs = 0;
};

bool cardInfo(ULWord index, CardInfo *info)
{
    CNTV2Card card;
    if (!CNTV2DeviceScanner::GetDeviceAtIndex(index, card) || !card.IsOpen())
        return false;
    std::string serial;
    info->id = card.GetSerialNumberString(serial) && !serial.empty()
        ? QStringLiteral("serial:%1").arg(QString::fromStdString(serial))
        : QStringLiteral("index:%1").arg(index);
    info->name = QString::fromStdString(card.GetDisplayName());
    info->sdiInputs = ::NTV2DeviceGetNumVideoInputs(card.GetDeviceID());
    info->ltcInputs = ::NTV2DeviceGetNumLTCInputs(card.GetDeviceID());
    return true;
}

// RP188 low/high words use the LTC bit layout (BCD, drop-frame flag in bit 10).
bool decodeRp188(ULWord lo, ULWord hi, int *h, int *m, int *s, int *f, bool *drop)
{
    if (lo == 0xFFFFFFFF && hi == 0xFFFFFFFF)
        return false;
    *f = int(lo & 0xF) + 10 * int((lo >> 8) & 0x3);
    *drop = (lo >> 10) & 1;
    *s = int((lo >> 16) & 0xF) + 10 * int((lo >> 24) & 0x7);
    *m = int(hi & 0xF) + 10 * int((hi >> 8) & 0x7);
    *h = int((hi >> 16) & 0xF) + 10 * int((hi >> 24) & 0x3);
    return *f < 40 && *s < 60 && *m < 60 && *h < 24;
}

} // namespace

AjaInput::AjaInput(QObject *parent)
    : TimecodeInput(parent)
{
}

AjaInput::~AjaInput()
{
    stop();
}

QList<TimecodeInput::Device> AjaInput::devices() const
{
    QList<Device> list;
    CardInfo info;
    for (ULWord i = 0; i < 16 && cardInfo(i, &info); ++i) {
        QStringList channels;
        for (int n = 0; n < info.sdiInputs; ++n)
            channels << tr("SDI %1").arg(n + 1);
        for (int n = 0; n < info.ltcInputs; ++n)
            channels << tr("LTC %1").arg(n + 1);
        if (!channels.isEmpty())
            list.append({info.id, info.name, channels});
    }
    return list;
}

bool AjaInput::start(const QString &deviceId, int channel)
{
    stop();
    CardInfo info;
    for (ULWord i = 0; i < 16 && cardInfo(i, &info); ++i) {
        if (info.id != deviceId)
            continue;
        if (channel >= info.sdiInputs + info.ltcInputs) {
            setError(tr("That input isn't on this card"));
            return false;
        }
        m_stop = false;
        m_thread = std::thread(&AjaInput::run, this, int(i), info.sdiInputs, channel);
        setError(QString());
        return true;
    }
    setError(tr("AJA card not found (is the AJA driver installed?)"));
    return false;
}

void AjaInput::stop()
{
    m_stop = true;
    if (m_thread.joinable())
        m_thread.join();
}

// Reads the chosen input every few ms and reports each new timecode value. The
// registers are latched once per frame, so a change means a new frame has just
// finished arriving: it started one frame period (measured) earlier.
void AjaInput::run(int deviceIndex, int sdiInputs, int channel)
{
    CNTV2Card card;
    if (!CNTV2DeviceScanner::GetDeviceAtIndex(ULWord(deviceIndex), card))
        return;
    const bool sdi = channel < sdiInputs;
    const NTV2Channel sdiChannel = NTV2Channel(channel);
    const UWord ltcInput = UWord(channel - sdiInputs);

    ULWord lastLo = 0, lastHi = 0;
    qint64 lastChange = 0;
    qint64 period = 40'000'000; // refined from the input
    while (!m_stop.load()) {
        ULWord lo = 0xFFFFFFFF, hi = 0xFFFFFFFF;
        bool ok = false;
        if (sdi) {
            NTV2_RP188 rp188;
            ok = card.GetRP188Data(sdiChannel, rp188) && rp188.IsValid();
            lo = rp188.fLo;
            hi = rp188.fHi;
        } else {
            RP188_STRUCT rp188 = {};
            ok = card.ReadAnalogLTCInput(ltcInput, rp188);
            lo = rp188.Low;
            hi = rp188.High;
        }
        const qint64 now = monoNowNs();
        if (ok && (lo != lastLo || hi != lastHi)) {
            if (lastChange != 0) {
                const qint64 interval = now - lastChange;
                if (interval > 10'000'000 && interval < 50'000'000) // 20-100 fps
                    period = (period * 7 + interval) / 8;
            }
            lastLo = lo;
            lastHi = hi;
            lastChange = now;
            int h, m, s, f;
            bool drop;
            if (decodeRp188(lo, hi, &h, &m, &s, &f, &drop))
                emit frameDecoded(h, m, s, f, drop, now - period);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}
