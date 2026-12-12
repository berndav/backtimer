#include "audioltcinput.h"

#include <QAudioDevice>
#include <QAudioSource>
#include <QCoreApplication>
#include <QMediaDevices>
#include <QPermissions>

AudioLtcInput::AudioLtcInput(QObject *parent)
    : TimecodeInput(parent)
{
}

AudioLtcInput::~AudioLtcInput()
{
    stop();
}

QList<TimecodeInput::Device> AudioLtcInput::devices() const
{
    QList<Device> list;
    for (const QAudioDevice &d : QMediaDevices::audioInputs()) {
        QStringList channels;
        for (int c = 0; c < qMax(1, d.maximumChannelCount()); ++c)
            channels << tr("Channel %1").arg(c + 1);
        list.append({QString::fromUtf8(d.id()), d.description(), channels});
    }
    return list;
}

bool AudioLtcInput::start(const QString &deviceId, int channel)
{
    stop();
    m_deviceId = deviceId;
    m_channel = qMax(0, channel);

    // macOS asks the user once; until then (or if refused) there's no audio.
    QMicrophonePermission permission;
    switch (qApp->checkPermission(permission)) {
    case Qt::PermissionStatus::Granted:
        openDevice();
        break;
    case Qt::PermissionStatus::Undetermined:
        setError(tr("Waiting for microphone permission"));
        qApp->requestPermission(permission, this, [this](const QPermission &p) {
            if (p.status() == Qt::PermissionStatus::Granted)
                openDevice();
            else
                setError(tr("Microphone access is off for Backtimer (System Settings > Privacy)"));
        });
        break;
    case Qt::PermissionStatus::Denied:
        setError(tr("Microphone access is off for Backtimer (System Settings > Privacy)"));
        return false;
    }
    return true;
}

void AudioLtcInput::openDevice()
{
    QAudioDevice device;
    for (const QAudioDevice &d : QMediaDevices::audioInputs()) {
        if (QString::fromUtf8(d.id()) == m_deviceId)
            device = d;
    }
    if (device.isNull()) {
        setError(tr("Audio device not found"));
        return;
    }
    if (m_channel >= device.maximumChannelCount()) {
        setError(tr("The device has only %n channel(s)", nullptr, device.maximumChannelCount()));
        return;
    }

    QAudioFormat format = device.preferredFormat();
    format.setChannelCount(qMax(format.channelCount(), m_channel + 1));
    format.setSampleFormat(QAudioFormat::Float);
    if (!device.isFormatSupported(format))
        format.setSampleFormat(QAudioFormat::Int16);
    if (!device.isFormatSupported(format)) {
        setError(tr("The device has no usable audio format"));
        return;
    }

    m_format = format;
    m_decoder = std::make_unique<LtcDecoder>(format.sampleRate());
    m_source = std::make_unique<QAudioSource>(device, format);
    m_source->setBufferSize(format.bytesForDuration(100'000)); // 100 ms
    m_io = m_source->start();
    if (!m_io) {
        setError(tr("Could not open the audio device"));
        m_source.reset();
        return;
    }
    connect(m_io, &QIODevice::readyRead, this, &AudioLtcInput::onReadyRead);
    setError(QString());
}

void AudioLtcInput::stop()
{
    if (m_io)
        disconnect(m_io, nullptr, this, nullptr);
    if (m_source)
        m_source->stop();
    m_source.reset();
    m_io = nullptr;
    m_decoder.reset();
}

void AudioLtcInput::onReadyRead()
{
    if (!m_io || !m_decoder)
        return;
    const QByteArray data = m_io->readAll();
    const qint64 now = monoNowNs(); // roughly when the last sample arrived
    const int bytesPerFrame = m_format.bytesPerFrame();
    const qsizetype count = data.size() / bytesPerFrame;
    if (count == 0)
        return;

    m_mono.resize(count);
    const char *p = data.constData();
    for (qsizetype i = 0; i < count; ++i) {
        const char *frame = p + i * bytesPerFrame;
        m_mono[i] = m_format.normalizedSampleValue(frame + m_channel * m_format.bytesPerSample());
    }

    m_frames.clear();
    m_decoder->process(m_mono.constData(), count, m_frames);
    const qint64 end = m_decoder->samplesProcessed();
    const double nsPerSample = 1e9 / m_format.sampleRate();
    for (const LtcDecoder::Frame &f : std::as_const(m_frames)) {
        const qint64 startNs = now - qint64((end - f.startSample) * nsPerSample);
        emit frameDecoded(f.label.hours, f.label.minutes, f.label.seconds, f.label.frames,
                          f.dropFlag, startNs);
    }
}
