#include "timecodereader.h"

TimecodeReader::TimecodeReader(QObject *parent)
    : QObject(parent)
{
    m_mono.start();
    m_refresh.setInterval(10); // well under a frame at 30 fps
    m_refresh.setTimerType(Qt::PreciseTimer);
    connect(&m_refresh, &QTimer::timeout, this, &TimecodeReader::onRefresh);
}

void TimecodeReader::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    // Start afresh either way: switching back to TC must lock on again.
    const bool wasNoSignal = m_tracker.status() == TimecodeTracker::NoSignal;
    const int oldRate = m_tracker.nominalRate();
    m_tracker.reset();
    if (enabled)
        m_refresh.start();
    else
        m_refresh.stop();
    emit enabledChanged();
    if (!wasNoSignal)
        emit statusChanged();
    if (oldRate != 0)
        emit rateChanged();
    updateText();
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
    return m_tracker.timeOfDayMsAt(m_mono.nsecsElapsed());
}

void TimecodeReader::feedFrame(int hours, int minutes, int seconds, int frames, bool dropFlag)
{
    if (!m_enabled)
        return;
    apply(m_tracker.feed({hours, minutes, seconds, frames}, dropFlag, m_mono.nsecsElapsed()));
    updateText();
}

void TimecodeReader::onRefresh()
{
    apply(m_tracker.update(m_mono.nsecsElapsed()));
    updateText();
}

void TimecodeReader::apply(const TimecodeTracker::Changes &changes)
{
    if (changes.status)
        emit statusChanged();
    if (changes.rate)
        emit rateChanged();
    if (changes.jumped)
        emit jumped();
}

void TimecodeReader::updateText()
{
    const QString text = m_tracker.hasTime()
        ? Timecode::format(m_tracker.labelAt(m_mono.nsecsElapsed()))
        : QString();
    if (text != m_text) {
        m_text = text;
        emit textChanged();
    }
}
