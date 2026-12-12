#pragma once

#include "timecodeinput.h"

// Timecode embedded in the video on a Blackmagic DeckLink / UltraStudio input
// (RP188 / ATC over SDI, or VITC). The video format is detected automatically.
// Built only when the DeckLink SDK is found (DECKLINK_SDK_DIR); needs the
// Blackmagic Desktop Video driver at run time.
class DeckLinkInput : public TimecodeInput
{
    Q_OBJECT

public:
    explicit DeckLinkInput(QObject *parent = nullptr);
    ~DeckLinkInput() override;

    QList<Device> devices() const override;
    bool start(const QString &deviceId, int channel) override;
    void stop() override;

private:
    class Callback;
    struct Private;
    Private *d;
};
