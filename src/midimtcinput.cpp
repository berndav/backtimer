#include "midimtcinput.h"

#include <CoreMIDI/CoreMIDI.h>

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

QString endpointName(MIDIEndpointRef endpoint)
{
    CFStringRef name = nullptr;
    MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name);
    return cfToQString(name);
}

QString endpointId(MIDIEndpointRef endpoint)
{
    SInt32 id = 0;
    MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyUniqueID, &id);
    return QString::number(id);
}

// Number of 32-bit words in a Universal MIDI Packet, by message type.
int umpWords(quint32 word)
{
    static const int sizes[16] = {1, 1, 1, 2, 2, 4, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4};
    return sizes[word >> 28];
}

} // namespace

struct MidiMtcInput::Private {
    MIDIClientRef client = 0;
    MIDIPortRef port = 0;
    MIDIEndpointRef source = 0;
    std::atomic<bool> running{false};
};

MidiMtcInput::MidiMtcInput(QObject *parent)
    : TimecodeInput(parent)
    , d(new Private)
{
}

MidiMtcInput::~MidiMtcInput()
{
    stop();
    if (d->client)
        MIDIClientDispose(d->client);
    delete d;
}

QList<TimecodeInput::Device> MidiMtcInput::devices() const
{
    QList<Device> list;
    const ItemCount count = MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < count; ++i) {
        const MIDIEndpointRef e = MIDIGetSource(i);
        list.append({endpointId(e), endpointName(e), {}});
    }
    return list;
}

bool MidiMtcInput::start(const QString &deviceId, int channel)
{
    Q_UNUSED(channel); // MTC is system-wide on a port
    stop();

    MIDIEndpointRef source = 0;
    const ItemCount count = MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < count; ++i) {
        if (endpointId(MIDIGetSource(i)) == deviceId)
            source = MIDIGetSource(i);
    }
    if (!source) {
        setError(tr("MIDI source not found"));
        return false;
    }

    if (!d->client && MIDIClientCreate(CFSTR("Backtimer"), nullptr, nullptr, &d->client) != noErr) {
        setError(tr("Could not open CoreMIDI"));
        return false;
    }

    m_parser.reset();
    MidiMtcInput *self = this;
    std::atomic<bool> *running = &d->running;
    const OSStatus status = MIDIInputPortCreateWithProtocol(
        d->client, CFSTR("Timecode in"), kMIDIProtocol_1_0, &d->port,
        ^(const MIDIEventList *list, void *) {
            if (!running->load())
                return;
            // Turn MIDI 1.0 UMPs back into a byte stream for the parser.
            const MIDIEventPacket *packet = &list->packet[0];
            for (UInt32 p = 0; p < list->numPackets; ++p) {
                UInt32 i = 0;
                while (i < packet->wordCount) {
                    const quint32 w0 = packet->words[i];
                    const int words = umpWords(w0);
                    const int type = int(w0 >> 28);
                    if (type == 1) { // system common / real time
                        quint8 bytes[3] = {quint8(w0 >> 16), quint8((w0 >> 8) & 0x7F), quint8(w0 & 0x7F)};
                        const int n = bytes[0] == 0xF1 || bytes[0] == 0xF3 ? 2 : bytes[0] == 0xF2 ? 3 : 1;
                        self->handleBytes(bytes, n);
                    } else if (type == 3 && i + 1 < packet->wordCount) { // 7-bit SysEx
                        const quint32 w1 = packet->words[i + 1];
                        const int form = int((w0 >> 20) & 0xF);
                        const int n = qMin(6, int((w0 >> 16) & 0xF));
                        const quint8 data[6] = {quint8(w0 >> 8), quint8(w0), quint8(w1 >> 24),
                                                quint8(w1 >> 16), quint8(w1 >> 8), quint8(w1)};
                        quint8 bytes[8];
                        int k = 0;
                        if (form == 0 || form == 1) // complete or start
                            bytes[k++] = 0xF0;
                        for (int j = 0; j < n; ++j)
                            bytes[k++] = data[j] & 0x7F;
                        if (form == 0 || form == 3) // complete or end
                            bytes[k++] = 0xF7;
                        self->handleBytes(bytes, k);
                    }
                    i += UInt32(words);
                }
                packet = MIDIEventPacketNext(packet);
            }
        });
    if (status != noErr) {
        setError(tr("Could not open a MIDI input port"));
        return false;
    }
    d->source = source;
    d->running = true;
    if (MIDIPortConnectSource(d->port, source, nullptr) != noErr) {
        stop();
        setError(tr("Could not connect to the MIDI source"));
        return false;
    }
    setError(QString());
    return true;
}

void MidiMtcInput::stop()
{
    d->running = false;
    if (d->port) {
        if (d->source)
            MIDIPortDisconnectSource(d->port, d->source);
        MIDIPortDispose(d->port);
    }
    d->port = 0;
    d->source = 0;
}

void MidiMtcInput::handleBytes(const quint8 *bytes, int count)
{
    for (int i = 0; i < count; ++i) {
        MtcParser::Frame f;
        if (!m_parser.feed(bytes[i], &f))
            continue;
        // A frame is reported on the quarter frame that ends 3/4 of the way into
        // the frame before it, so the frame itself starts a quarter frame later.
        const qint64 startNs = monoNowNs() + 1'000'000'000LL / (f.nominal * 4);
        emit frameDecoded(f.label.hours, f.label.minutes, f.label.seconds, f.label.frames, f.drop, startNs);
    }
}
