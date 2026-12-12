#pragma once

#include <QDeadlineTimer>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

// Monotonic time in ns shared by every timecode input and the reader. It is a
// steady clock with the same epoch in every thread, so an input can stamp a
// frame where it was decoded and the reader can use the stamp later.
inline qint64 monoNowNs()
{
    return QDeadlineTimer::current(Qt::PreciseTimer).deadlineNSecs();
}

// A source of decoded timecode frames (LTC audio, MIDI timecode, video card).
// Inputs may emit frameDecoded from any thread; TimecodeReader connects to it
// queued. The timestamp is when the frame *started*, on monoNowNs().
class TimecodeInput : public QObject
{
    Q_OBJECT

public:
    struct Device {
        QString id;     // stable across runs where the platform allows
        QString name;   // shown to the user
        QStringList channels; // inputs on the device to choose from; empty if nothing to choose
    };

    using QObject::QObject;
    ~TimecodeInput() override = default;

    virtual QList<Device> devices() const = 0;
    // Starts reading. channel is 0-based (audio channel, or video input).
    // Returns false and sets errorString() if it can't start.
    virtual bool start(const QString &deviceId, int channel) = 0;
    virtual void stop() = 0;

    QString errorString() const { return m_error; }

signals:
    void frameDecoded(int hours, int minutes, int seconds, int frames, bool dropFlag, qint64 startNs);
    void errorChanged();

protected:
    void setError(const QString &error)
    {
        if (error == m_error)
            return;
        m_error = error;
        emit errorChanged();
    }

private:
    QString m_error;
};
