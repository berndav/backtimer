#pragma once

#include <QString>

// SMPTE timecode labels and frame counts. A frame count is the number of
// frames since 00:00:00:00, so consecutive frames always differ by one even
// in drop-frame, where some labels are skipped.
namespace Timecode {

struct Label {
    int hours = 0;
    int minutes = 0;
    int seconds = 0;
    int frames = 0;

    bool operator==(const Label &o) const
    {
        return hours == o.hours && minutes == o.minutes && seconds == o.seconds && frames == o.frames;
    }
};

// Drop-frame is only defined (here) for 30 fps nominal: labels :00 and :01 are
// skipped at the start of every minute except every tenth.
inline bool usesDrop(int nominal, bool drop) { return drop && nominal == 30; }

inline qint64 framesPerDay(int nominal, bool drop)
{
    const qint64 frames = qint64(nominal) * 86400;
    return usesDrop(nominal, drop) ? frames - 2 * (1440 - 144) : frames;
}

inline bool isValid(const Label &l, int nominal, bool drop)
{
    if (l.hours < 0 || l.hours > 23 || l.minutes < 0 || l.minutes > 59 || l.seconds < 0
        || l.seconds > 59 || l.frames < 0 || l.frames >= nominal)
        return false;
    // Dropped labels never occur.
    return !(usesDrop(nominal, drop) && l.seconds == 0 && l.frames < 2 && l.minutes % 10 != 0);
}

inline qint64 toFrameCount(const Label &l, int nominal, bool drop)
{
    const qint64 totalMinutes = 60 * l.hours + l.minutes;
    qint64 n = (qint64(l.hours) * 3600 + l.minutes * 60 + l.seconds) * nominal + l.frames;
    if (usesDrop(nominal, drop))
        n -= 2 * (totalMinutes - totalMinutes / 10);
    return n;
}

inline Label fromFrameCount(qint64 n, int nominal, bool drop)
{
    const qint64 perDay = framesPerDay(nominal, drop);
    n %= perDay;
    if (n < 0)
        n += perDay;
    if (usesDrop(nominal, drop)) {
        // Add back the dropped labels: 18 per ten minutes, 2 per minute after the first.
        const qint64 d = n / 17982;
        const qint64 m = n % 17982;
        n += 18 * d + 2 * ((m - 2) / 1798); // (m - 2) / 1798 is 0 for m < 2 (truncates toward 0)
    }
    Label l;
    l.frames = int(n % nominal);
    l.seconds = int((n / nominal) % 60);
    l.minutes = int((n / (qint64(nominal) * 60)) % 60);
    l.hours = int(n / (qint64(nominal) * 3600));
    return l;
}

// hh:mm:ss:ff, always with a colon before the frames (the rate flag shows DF).
inline QString format(const Label &l)
{
    return QStringLiteral("%1:%2:%3:%4")
        .arg(l.hours, 2, 10, QLatin1Char('0'))
        .arg(l.minutes, 2, 10, QLatin1Char('0'))
        .arg(l.seconds, 2, 10, QLatin1Char('0'))
        .arg(l.frames, 2, 10, QLatin1Char('0'));
}

} // namespace Timecode
