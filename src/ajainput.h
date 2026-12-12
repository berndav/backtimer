#pragma once

#include <atomic>
#include <thread>

#include "timecodeinput.h"

// Timecode from an AJA card: RP188 (ATC/VITC) on an SDI input, or the analog
// LTC input. Read-only: it never changes the card's configuration, so it is
// safe beside a playout app using the same card. (On cards where LTC shares
// the reference connector, enable LTC in AJA Control Panel.) Built only when
// AJA_SDK_DIR is set; needs the AJA driver at run time.
class AjaInput : public TimecodeInput
{
    Q_OBJECT

public:
    explicit AjaInput(QObject *parent = nullptr);
    ~AjaInput() override;

    QList<Device> devices() const override;
    bool start(const QString &deviceId, int channel) override;
    void stop() override;

private:
    void run(int deviceIndex, int sdiInputs, int channel);

    std::thread m_thread;
    std::atomic<bool> m_stop{false};
};
