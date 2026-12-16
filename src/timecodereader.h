#pragma once

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include "timecodetracker.h"

class TimecodeInput;

// House timecode as a time-of-day source. ShowClock owns it
// (showClock.timecode) and enables it when TC is the source; while enabled it
// runs the chosen input (LTC audio, MIDI timecode, DeckLink, AJA), which
// reports timestamped frames, and TimecodeTracker does the rest.
//
// Frames are stamped on monoNowNs(), a steady clock: the time source's own
// reference for interpolating and freewheeling between frames, not a separate
// item stopwatch. ShowClock still derives every clock from the one time of day.
class TimecodeReader : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("TimecodeReader is owned by ShowClock")

    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(int nominalRate READ nominalRate NOTIFY rateChanged)
    Q_PROPERTY(bool dropFrame READ dropFrame NOTIFY rateChanged)
    Q_PROPERTY(bool pulldown READ pulldown NOTIFY rateChanged)
    Q_PROPERTY(QString rateText READ rateText NOTIFY rateChanged)

    // Input selection, saved in QSettings tc/input, tc/device, tc/channel.
    Q_PROPERTY(QVariantList inputTypes READ inputTypes CONSTANT)
    Q_PROPERTY(int inputType READ inputType WRITE setInputType NOTIFY inputChanged)
    Q_PROPERTY(QString device READ device WRITE setDevice NOTIFY inputChanged)
    Q_PROPERTY(int channel READ channel WRITE setChannel NOTIFY inputChanged)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QString inputError READ inputError NOTIFY inputErrorChanged)

public:
    enum Status {
        NoSignal = TimecodeTracker::NoSignal,   // never locked since enabled
        Locked = TimecodeTracker::Locked,       // following the input
        Freewheel = TimecodeTracker::Freewheel, // input lost: counting on from the last frame
    };
    Q_ENUM(Status)

    explicit TimecodeReader(QObject *parent = nullptr);
    ~TimecodeReader() override;

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    Status status() const { return Status(m_tracker.status()); }
    QString text() const { return m_text; } // hh:mm:ss:ff, empty with no time
    int nominalRate() const { return m_tracker.nominalRate(); }
    bool dropFrame() const { return m_tracker.dropFrame(); }
    bool pulldown() const { return m_tracker.pulldown(); }
    QString rateText() const; // "25", "24", "30 DF", "30 NDF"

    bool hasTime() const { return m_tracker.hasTime(); }
    qint64 timeOfDayMs() const; // ms since midnight, only when hasTime()

    QVariantList inputTypes() const; // [{ value, text }] for the inputs built in
    int inputType() const { return m_inputType; }
    void setInputType(int type);
    QString device() const { return m_device; }
    void setDevice(const QString &device);
    int channel() const { return m_channel; }
    void setChannel(int channel);
    QVariantList devices() const { return m_devices; } // [{ id, name, channels: [names] }]
    QString inputError() const;

    Q_INVOKABLE void refreshDevices();
    static QString inputTypeName(int type);

    // For an input that has no timestamp of its own: the frame starts now.
    Q_INVOKABLE void feedFrame(int hours, int minutes, int seconds, int frames, bool dropFlag);

signals:
    void enabledChanged();
    void statusChanged();
    void textChanged();
    void rateChanged();
    void inputChanged();
    void devicesChanged();
    void inputErrorChanged();
    void jumped(); // the time moved discontinuously: ShowClock realigns its tick

private:
    void onFrame(int hours, int minutes, int seconds, int frames, bool dropFlag, qint64 startNs);
    void onRefresh();
    void apply(const TimecodeTracker::Changes &changes);
    void updateText();
    void resetTracker();
    void restartInput();
    void saveInput();

    TimecodeTracker m_tracker;
    QTimer m_refresh; // notices loss and advances the text between frames
    QString m_text;
    bool m_enabled = false;

    int m_inputType = 0;
    QString m_device;
    int m_channel = 0;
    QVariantList m_devices;
    QPointer<TimecodeInput> m_input;
};
