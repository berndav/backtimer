#pragma once

#include <QList>

class QObject;
class TimecodeInput;

// The kinds of timecode input. Values are saved in settings: don't renumber.
namespace TimecodeInputs {

enum Type {
    AudioLtc = 0, // LTC on an audio input (USB audio, dedicated TC boxes as audio)
    MidiMtc = 1,  // MIDI timecode (dedicated USB TC readers, LTC-to-MTC converters)
    DeckLink = 2, // Blackmagic DeckLink / UltraStudio: timecode in the video
    Aja = 3,      // AJA video cards: timecode in the video, or LTC in
};

// The types built into this copy of the app, in menu order.
QList<int> available();
TimecodeInput *create(int type, QObject *parent);

} // namespace TimecodeInputs
