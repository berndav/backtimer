#pragma once

#include <QAudioFormat>
#include <QPointer>

#include <memory>

#include "ltcdecoder.h"
#include "timecodeinput.h"

class QAudioSource;
class QIODevice;

// LTC on any audio input: built-in, USB audio interfaces, and dedicated
// timecode boxes that appear as USB audio. Reads one chosen channel.
class AudioLtcInput : public TimecodeInput
{
    Q_OBJECT

public:
    explicit AudioLtcInput(QObject *parent = nullptr);
    ~AudioLtcInput() override;

    QList<Device> devices() const override;
    bool start(const QString &deviceId, int channel) override;
    void stop() override;

private:
    void openDevice();
    void onReadyRead();

    QString m_deviceId;
    int m_channel = 0;
    std::unique_ptr<QAudioSource> m_source;
    QPointer<QIODevice> m_io;
    QAudioFormat m_format;
    std::unique_ptr<LtcDecoder> m_decoder;
    QList<float> m_mono;
    QList<LtcDecoder::Frame> m_frames;
};
