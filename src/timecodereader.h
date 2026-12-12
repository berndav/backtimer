#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include "timecodetracker.h"

// House timecode as a time-of-day source. An input (LTC decoder, etc.) calls
// feedFrame() for every frame it decodes; TimecodeTracker does the rest.
// ShowClock owns it (showClock.timecode) and enables it when TC is the source.
//
// The monotonic QElapsedTimer here is the timecode source's own reference for
// interpolating and freewheeling between frames, not a separate item stopwatch:
// ShowClock still derives every clock from the one time of day.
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

public:
    enum Status {
        NoSignal = TimecodeTracker::NoSignal,   // never locked since enabled
        Locked = TimecodeTracker::Locked,       // following the input
        Freewheel = TimecodeTracker::Freewheel, // input lost: counting on from the last frame
    };
    Q_ENUM(Status)

    explicit TimecodeReader(QObject *parent = nullptr);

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

    // Called by an input for each decoded frame.
    Q_INVOKABLE void feedFrame(int hours, int minutes, int seconds, int frames, bool dropFlag);

signals:
    void enabledChanged();
    void statusChanged();
    void textChanged();
    void rateChanged();
    void jumped(); // the time moved discontinuously: ShowClock realigns its tick

private:
    void onRefresh();
    void apply(const TimecodeTracker::Changes &changes);
    void updateText();

    TimecodeTracker m_tracker;
    QElapsedTimer m_mono;
    QTimer m_refresh; // notices loss and advances the text between frames
    QString m_text;
    bool m_enabled = false;
};
