#pragma once

#include <QDateTime>
#include <QObject>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include "ntpclient.h"
#include "rundownmodel.h"
#include "timecodereader.h"

// Drives the live side of the show: time of day, which item is on air,
// time remaining on it, and the (planned or live) pad.
//
// Synchronized timing: every value is worked out from one whole-second time
// of day (m_now), which only changes on a tick timed to the second boundary.
// Item starts are snapped to the nearest whole second of that clock, so the
// time of day, remaining time, pad and time-to clocks all turn over together.
class ShowClock : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(RundownModel *rundown READ rundown WRITE setRundown NOTIFY rundownChanged)
    Q_PROPERTY(NtpClient *ntp READ ntp CONSTANT)
    Q_PROPERTY(TimecodeReader *timecode READ timecode CONSTANT)
    Q_PROPERTY(TimeSource timeSource READ timeSource WRITE setTimeSource NOTIFY timeSourceChanged)
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)
    Q_PROPERTY(bool paused READ isPaused NOTIFY pausedChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)

    Q_PROPERTY(QString currentNumber READ currentNumber NOTIFY currentItemChanged)
    Q_PROPERTY(QString currentDescription READ currentDescription NOTIFY currentItemChanged)
    Q_PROPERTY(QString currentLengthText READ currentLengthText NOTIFY currentItemChanged)
    Q_PROPERTY(bool currentBigTimer READ currentBigTimer NOTIFY currentItemChanged)
    Q_PROPERTY(bool hasNext READ hasNext NOTIFY currentItemChanged)
    Q_PROPERTY(QString nextNumber READ nextNumber NOTIFY currentItemChanged)
    Q_PROPERTY(QString nextDescription READ nextDescription NOTIFY currentItemChanged)
    Q_PROPERTY(QString nextLengthText READ nextLengthText NOTIFY currentItemChanged)

    Q_PROPERTY(QString timeOfDay READ timeOfDay NOTIFY ticked)
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY ticked)
    Q_PROPERTY(QString remainingText READ remainingText NOTIFY ticked)
    Q_PROPERTY(bool overrun READ isOverrun NOTIFY ticked)
    Q_PROPERTY(int padSeconds READ padSeconds NOTIFY ticked)
    Q_PROPERTY(QString padText READ padText NOTIFY ticked)
    Q_PROPERTY(QString projectedEndText READ projectedEndText NOTIFY ticked)
    Q_PROPERTY(TimeToMode timeToMode READ timeToMode NOTIFY ticked)
    Q_PROPERTY(QString timeToText READ timeToText NOTIFY ticked)

public:
    // What the "time to" clock is counting down to, by the wall clock
    // (independent of whether the rundown is running).
    enum TimeToMode {
        NoTimeTo,    // show is over (and the rundown is not running)
        TimeToShow,  // before the show start
        TimeToEnd,   // between show start and end
        TimePastEnd, // past the end while the rundown is still running
    };
    Q_ENUM(TimeToMode)

    // Where the time of day comes from. Saved in QSettings "clock/source".
    enum TimeSource {
        SystemClock, // the computer clock as it is
        Ntp,         // computer clock + NtpClient offset
        Timecode,    // house timecode; the computer clock until it first locks
    };
    Q_ENUM(TimeSource)

    explicit ShowClock(QObject *parent = nullptr);

    RundownModel *rundown() const { return m_rundown; }
    void setRundown(RundownModel *rundown);
    NtpClient *ntp() const { return m_ntp; }
    TimecodeReader *timecode() const { return m_timecode; }
    TimeSource timeSource() const { return m_source; }
    void setTimeSource(TimeSource source);

    // running: a show is in progress (an item is on air), paused or not.
    bool isRunning() const { return m_running; }
    bool isPaused() const { return m_paused; }
    int currentIndex() const { return m_current.isValid() ? m_current.row() : -1; }

    QString currentNumber() const;
    QString currentDescription() const;
    QString currentLengthText() const;
    bool currentBigTimer() const;
    bool hasNext() const;
    QString nextNumber() const;
    QString nextDescription() const;
    QString nextLengthText() const;

    QString timeOfDay() const;
    int remainingSeconds() const;
    QString remainingText() const;
    bool isOverrun() const;
    int padSeconds() const;
    QString padText() const;
    QString projectedEndText() const;
    TimeToMode timeToMode() const;
    QString timeToText() const;

    Q_INVOKABLE void start(int fromRow = 0);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void toggle(int fromRow);
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void next();
    Q_INVOKABLE void backup();

signals:
    void rundownChanged();
    void timeSourceChanged();
    void runningChanged();
    void pausedChanged();
    void currentIndexChanged();
    void currentItemChanged();
    void ticked();

private:
    void onTick();
    void tick(bool force);
    void scheduleTick();
    QDateTime sourceNow() const;
    void setCurrentRow(int row);
    void setRunning(bool running);
    void setPaused(bool paused);
    void halt();
    static QString sourceName(TimeSource source);
    QString itemLabel(int row) const;
    QString nowLabel() const;
    void emitCurrent();
    const ShowItem *itemAt(int row) const;
    QDateTime projectedEnd() const;
    QDateTime showEnd() const;
    TimeToMode timeTo(QDateTime *target) const;

    NtpClient *m_ntp;      // declared before m_now: sourceNow() uses it
    TimecodeReader *m_timecode;
    TimeSource m_source = SystemClock;
    QPointer<RundownModel> m_rundown;
    QPersistentModelIndex m_current;
    QDateTime m_itemStart; // whole second the on-air item started (snapped)
    QTimer m_ticker;
    QDateTime m_now;       // current time of day, floored to the whole second
    bool m_running = false;
    bool m_paused = false;
    int m_pausedElapsed = 0; // while paused: whole seconds the on-air item had run
    int m_removedRow = -1;
};
