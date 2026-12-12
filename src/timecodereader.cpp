#include "timecodereader.h"

#include <QLoggingCategory>
#include <QSettings>

#include "timecodeinput.h"
#include "timecodeinputs.h"

Q_LOGGING_CATEGORY(lcTc, "backtimer.tc", QtInfoMsg)

namespace {

const QString InputKey = QStringLiteral("tc/input");
const QString DeviceKey = QStringLiteral("tc/device");
const QString ChannelKey = QStringLiteral("tc/channel");

} // namespace

TimecodeReader::TimecodeReader(QObject *parent)
    : QObject(parent)
{
    m_refresh.setInterval(10); // well under a frame at 30 fps
    m_refresh.setTimerType(Qt::PreciseTimer);
    connect(&m_refresh, &QTimer::timeout, this, &TimecodeReader::onRefresh);

    const QSettings settings;
    const QList<int> types = TimecodeInputs::available();
    m_inputType = settings.value(InputKey, TimecodeInputs::AudioLtc).toInt();
    if (!types.contains(m_inputType))
        m_inputType = types.first();
    m_device = settings.value(DeviceKey).toString();
    m_channel = qMax(0, settings.value(ChannelKey, 0).toInt());
    refreshDevices();
}

TimecodeReader::~TimecodeReader()
{
    delete m_input;
}

void TimecodeReader::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    // Start afresh either way: switching back to TC must lock on again.
    resetTracker();
    if (enabled)
        m_refresh.start();
    else
        m_refresh.stop();
    restartInput();
    emit enabledChanged();
}

void TimecodeReader::resetTracker()
{
    const bool hadStatus = m_tracker.status() != TimecodeTracker::NoSignal;
    const bool hadRate = m_tracker.nominalRate() != 0;
    const bool hadTime = m_tracker.hasTime();
    m_tracker.reset();
    if (hadStatus)
        emit statusChanged();
    if (hadRate)
        emit rateChanged();
    if (hadTime)
        emit jumped();
    updateText();
}

// ----------------------------------------------------------------- input

QVariantList TimecodeReader::inputTypes() const
{
    QVariantList list;
    for (int type : TimecodeInputs::available()) {
        QString text;
        switch (type) {
        case TimecodeInputs::AudioLtc: text = tr("LTC on audio input"); break;
        case TimecodeInputs::MidiMtc: text = tr("MIDI timecode (MTC)"); break;
        case TimecodeInputs::DeckLink: text = tr("Blackmagic DeckLink"); break;
        case TimecodeInputs::Aja: text = tr("AJA"); break;
        }
        list.append(QVariantMap{{QStringLiteral("value"), type}, {QStringLiteral("text"), text}});
    }
    return list;
}

void TimecodeReader::setInputType(int type)
{
    if (type == m_inputType || !TimecodeInputs::available().contains(type))
        return;
    m_inputType = type;
    m_device.clear(); // device ids belong to one kind of input
    m_channel = 0;
    saveInput();
    refreshDevices();
    emit inputChanged();
    resetTracker();
    restartInput();
}

void TimecodeReader::setDevice(const QString &device)
{
    if (device == m_device)
        return;
    m_device = device;
    saveInput();
    emit inputChanged();
    resetTracker();
    restartInput();
}

void TimecodeReader::setChannel(int channel)
{
    channel = qMax(0, channel);
    if (channel == m_channel)
        return;
    m_channel = channel;
    saveInput();
    emit inputChanged();
    resetTracker();
    restartInput();
}

void TimecodeReader::saveInput()
{
    QSettings settings;
    settings.setValue(InputKey, m_inputType);
    settings.setValue(DeviceKey, m_device);
    settings.setValue(ChannelKey, m_channel);
}

void TimecodeReader::refreshDevices()
{
    // The running input can list devices; otherwise make a short-lived one.
    TimecodeInput *lister = m_input ? m_input.data() : TimecodeInputs::create(m_inputType, nullptr);
    QVariantList list;
    if (lister) {
        for (const TimecodeInput::Device &d : lister->devices()) {
            list.append(QVariantMap{{QStringLiteral("id"), d.id},
                                    {QStringLiteral("name"), d.name},
                                    {QStringLiteral("channels"), d.channels}});
        }
        if (lister != m_input)
            delete lister;
    }
    if (list != m_devices) {
        m_devices = list;
        emit devicesChanged();
    }
}

QString TimecodeReader::inputError() const
{
    if (!m_enabled)
        return QString();
    if (m_devices.isEmpty())
        return tr("No devices found");
    return m_input ? m_input->errorString() : QString();
}

void TimecodeReader::restartInput()
{
    delete m_input; // stops it
    m_input = nullptr;

    if (m_enabled) {
        refreshDevices();
        // The saved device, or the first one if it isn't there (not saved, so a
        // missing device is used again when it comes back).
        QString device;
        for (const QVariant &v : std::as_const(m_devices)) {
            if (v.toMap().value(QStringLiteral("id")).toString() == m_device)
                device = m_device;
        }
        if (device.isEmpty() && !m_devices.isEmpty())
            device = m_devices.first().toMap().value(QStringLiteral("id")).toString();

        if (!device.isEmpty()) {
            m_input = TimecodeInputs::create(m_inputType, this);
            if (m_input) {
                // Queued: inputs may report from their own threads.
                connect(m_input, &TimecodeInput::frameDecoded, this, &TimecodeReader::onFrame,
                        Qt::QueuedConnection);
                connect(m_input, &TimecodeInput::errorChanged, this, &TimecodeReader::inputErrorChanged);
                if (!m_input->start(device, m_channel))
                    qCWarning(lcTc) << "TC input:" << m_input->errorString();
            }
        }
    }
    emit inputErrorChanged();
}

// ---------------------------------------------------------------- frames

void TimecodeReader::feedFrame(int hours, int minutes, int seconds, int frames, bool dropFlag)
{
    onFrame(hours, minutes, seconds, frames, dropFlag, monoNowNs());
}

void TimecodeReader::onFrame(int hours, int minutes, int seconds, int frames, bool dropFlag, qint64 startNs)
{
    if (!m_enabled)
        return;
    apply(m_tracker.feed({hours, minutes, seconds, frames}, dropFlag, startNs));
    updateText();
}

void TimecodeReader::onRefresh()
{
    apply(m_tracker.update(monoNowNs()));
    updateText();
}

void TimecodeReader::apply(const TimecodeTracker::Changes &changes)
{
    if (changes.status) {
        switch (m_tracker.status()) {
        case TimecodeTracker::Locked:
            qCInfo(lcTc) << "TC locked" << rateText() << "at" << Timecode::format(m_tracker.labelAt(monoNowNs()));
            break;
        case TimecodeTracker::Freewheel:
            qCInfo(lcTc) << "TC lost, freewheeling from" << Timecode::format(m_tracker.labelAt(monoNowNs()));
            break;
        case TimecodeTracker::NoSignal:
            break;
        }
        emit statusChanged();
    }
    if (changes.rate) {
        qCInfo(lcTc) << "TC rate" << rateText() << (m_tracker.pulldown() ? "(1000/1001)" : "");
        emit rateChanged();
    }
    if (changes.jumped)
        emit jumped();
}

void TimecodeReader::updateText()
{
    const QString text = m_tracker.hasTime() ? Timecode::format(m_tracker.labelAt(monoNowNs())) : QString();
    if (text != m_text) {
        m_text = text;
        emit textChanged();
    }
}

QString TimecodeReader::rateText() const
{
    switch (m_tracker.nominalRate()) {
    case 24:
        return QStringLiteral("24");
    case 25:
        return QStringLiteral("25");
    case 30:
        return m_tracker.dropFrame() ? QStringLiteral("30 DF") : QStringLiteral("30 NDF");
    default:
        return QString();
    }
}

qint64 TimecodeReader::timeOfDayMs() const
{
    return m_tracker.timeOfDayMsAt(monoNowNs());
}
