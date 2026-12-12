#include "decklinkinput.h"

#include <DeckLinkAPI.h>

#include <atomic>

namespace {

QString cfToQString(CFStringRef s)
{
    if (!s)
        return QString();
    const QString result = QString::fromCFString(s);
    CFRelease(s);
    return result;
}

// Stable id for a device: its persistent id if it has one, else its position.
QString deviceIdFor(IDeckLink *deckLink, int index)
{
    QString id = QStringLiteral("index:%1").arg(index);
    IDeckLinkProfileAttributes *attrs = nullptr;
    if (deckLink->QueryInterface(IID_IDeckLinkProfileAttributes, reinterpret_cast<void **>(&attrs)) == S_OK) {
        int64_t value = 0;
        if (attrs->GetInt(BMDDeckLinkPersistentID, &value) == S_OK)
            id = QStringLiteral("pid:%1").arg(value);
        attrs->Release();
    }
    return id;
}

bool canCapture(IDeckLink *deckLink)
{
    bool result = false;
    IDeckLinkProfileAttributes *attrs = nullptr;
    if (deckLink->QueryInterface(IID_IDeckLinkProfileAttributes, reinterpret_cast<void **>(&attrs)) == S_OK) {
        int64_t io = 0;
        result = attrs->GetInt(BMDDeckLinkVideoIOSupport, &io) == S_OK && (io & bmdDeviceSupportsCapture);
        attrs->Release();
    }
    return result;
}

// Walks the installed devices; `visit` returns true to stop (and keep the reference).
template <typename Visit>
void forEachDevice(Visit visit)
{
    IDeckLinkIterator *iterator = CreateDeckLinkIteratorInstance();
    if (!iterator)
        return; // no driver installed
    IDeckLink *deckLink = nullptr;
    int index = 0;
    while (iterator->Next(&deckLink) == S_OK) {
        const bool keep = canCapture(deckLink) && visit(deckLink, index);
        ++index;
        if (keep)
            break;
        deckLink->Release();
    }
    iterator->Release();
}

} // namespace

// Receives frames on the DeckLink driver's thread.
class DeckLinkInput::Callback : public IDeckLinkInputCallback
{
public:
    Callback(DeckLinkInput *owner, IDeckLinkInput *input)
        : m_owner(owner), m_input(input) {}

    std::atomic<bool> active{true};

    HRESULT QueryInterface(REFIID, LPVOID *ppv) override
    {
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG AddRef() override { return ++m_refs; }
    ULONG Release() override
    {
        const ULONG refs = --m_refs;
        if (refs == 0)
            delete this;
        return refs;
    }

    HRESULT VideoInputFormatChanged(BMDVideoInputFormatChangedEvents events, IDeckLinkDisplayMode *mode,
                                    BMDDetectedVideoInputFormatFlags) override
    {
        // Restart capture in the format actually arriving.
        if (!(events & bmdVideoInputDisplayModeChanged) || !mode)
            return S_OK;
        m_input->PauseStreams();
        m_input->EnableVideoInput(mode->GetDisplayMode(), bmdFormat8BitYUV, bmdVideoInputEnableFormatDetection);
        m_input->FlushStreams();
        m_input->StartStreams();
        return S_OK;
    }

    HRESULT VideoInputFrameArrived(IDeckLinkVideoInputFrame *frame, IDeckLinkAudioInputPacket *) override
    {
        if (!frame || !active.load())
            return S_OK;
        const qint64 arrived = monoNowNs();
        if (frame->GetFlags() & bmdFrameHasNoInputSource)
            return S_OK;

        IDeckLinkTimecode *tc = nullptr;
        if (frame->GetTimecode(bmdTimecodeRP188Any, &tc) != S_OK || !tc) {
            if (frame->GetTimecode(bmdTimecodeVITC, &tc) != S_OK || !tc)
                return S_OK;
        }
        uint8_t h = 0, m = 0, s = 0, f = 0;
        const bool ok = tc->GetComponents(&h, &m, &s, &f) == S_OK;
        const bool drop = tc->GetFlags() & bmdTimecodeIsDropFrame;
        tc->Release();
        if (!ok)
            return S_OK;

        // The frame is handed over once it has been fully received: it started
        // one frame duration earlier.
        BMDTimeValue time = 0, duration = 0;
        qint64 startNs = arrived;
        if (frame->GetStreamTime(&time, &duration, 1'000'000) == S_OK && duration > 0)
            startNs -= qint64(duration) * 1000;
        emit m_owner->frameDecoded(h, m, s, f, drop, startNs);
        return S_OK;
    }

private:
    DeckLinkInput *m_owner;
    IDeckLinkInput *m_input;
    std::atomic<ULONG> m_refs{1};
};

struct DeckLinkInput::Private {
    IDeckLink *deckLink = nullptr;
    IDeckLinkInput *input = nullptr;
    Callback *callback = nullptr;
};

DeckLinkInput::DeckLinkInput(QObject *parent)
    : TimecodeInput(parent)
    , d(new Private)
{
}

DeckLinkInput::~DeckLinkInput()
{
    stop();
    delete d;
}

QList<TimecodeInput::Device> DeckLinkInput::devices() const
{
    QList<Device> list;
    forEachDevice([&list](IDeckLink *deckLink, int index) {
        CFStringRef name = nullptr;
        deckLink->GetDisplayName(&name);
        list.append({deviceIdFor(deckLink, index), cfToQString(name), {}});
        return false;
    });
    return list;
}

bool DeckLinkInput::start(const QString &deviceId, int channel)
{
    Q_UNUSED(channel); // each DeckLink sub-device is one input
    stop();

    forEachDevice([this, &deviceId](IDeckLink *deckLink, int index) {
        if (deviceIdFor(deckLink, index) != deviceId)
            return false;
        d->deckLink = deckLink; // keeps the reference
        return true;
    });
    if (!d->deckLink) {
        setError(tr("DeckLink device not found (is Desktop Video installed?)"));
        return false;
    }
    if (d->deckLink->QueryInterface(IID_IDeckLinkInput, reinterpret_cast<void **>(&d->input)) != S_OK) {
        stop();
        setError(tr("This DeckLink device can't capture"));
        return false;
    }

    d->callback = new Callback(this, d->input);
    d->input->SetCallback(d->callback);
    // Any mode will do as a start: format detection switches to the real one.
    if (d->input->EnableVideoInput(bmdModeHD1080i50, bmdFormat8BitYUV, bmdVideoInputEnableFormatDetection) != S_OK
        || d->input->StartStreams() != S_OK) {
        stop();
        setError(tr("Could not start capture (the input may be in use by another app)"));
        return false;
    }
    setError(QString());
    return true;
}

void DeckLinkInput::stop()
{
    if (d->callback)
        d->callback->active = false;
    if (d->input) {
        d->input->StopStreams();
        d->input->DisableVideoInput();
        d->input->SetCallback(nullptr);
        d->input->Release();
        d->input = nullptr;
    }
    if (d->callback) {
        d->callback->Release();
        d->callback = nullptr;
    }
    if (d->deckLink) {
        d->deckLink->Release();
        d->deckLink = nullptr;
    }
}
