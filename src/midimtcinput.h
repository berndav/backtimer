#pragma once

#include "mtcparser.h"
#include "timecodeinput.h"

// MIDI timecode from any MIDI source: dedicated USB timecode readers and
// LTC-to-MTC converters (which appear as class-compliant USB MIDI devices),
// MIDI interfaces, or other apps. macOS (CoreMIDI) only for now.
class MidiMtcInput : public TimecodeInput
{
    Q_OBJECT

public:
    explicit MidiMtcInput(QObject *parent = nullptr);
    ~MidiMtcInput() override;

    QList<Device> devices() const override;
    bool start(const QString &deviceId, int channel) override;
    void stop() override;

    // Called on the CoreMIDI thread with MIDI 1.0 bytes.
    void handleBytes(const quint8 *bytes, int count);

private:
    struct Private;
    Private *d;
    MtcParser m_parser; // only touched on the CoreMIDI thread while running
};
