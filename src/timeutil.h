#pragma once

#include <QChar>
#include <QString>
#include <QStringList>
#include <QTime>

namespace TimeUtil {

// "mm:ss" with unbounded minutes (e.g. 75:00). Used for item lengths and countdowns.
inline QString formatMinSec(qint64 secs, bool withSign = false)
{
    const bool negative = secs < 0;
    const qint64 a = negative ? -secs : secs;
    QString s = QStringLiteral("%1:%2")
                    .arg(a / 60, 2, 10, QLatin1Char('0'))
                    .arg(a % 60, 2, 10, QLatin1Char('0'));
    if (negative)
        s.prepend(QLatin1Char('-'));
    else if (withSign)
        s.prepend(QLatin1Char('+'));
    return s;
}

// Item lengths and countdowns: "mm:ss" under an hour, "h:mm:ss" from an hour up
// (so 75 minutes is 1:15:00, not 75:00). Never negative; callers add any sign.
inline QString formatLength(qint64 secs)
{
    const qint64 a = secs < 0 ? -secs : secs;
    if (a < 3600)
        return formatMinSec(a);
    return QStringLiteral("%1:%2:%3")
        .arg(a / 3600)
        .arg((a % 3600) / 60, 2, 10, QLatin1Char('0'))
        .arg(a % 60, 2, 10, QLatin1Char('0'));
}

// "h:mm:ss" when an hour or more, otherwise "mm:ss". Used for totals and pad.
inline QString formatSpan(qint64 secs, bool withSign = false)
{
    const bool negative = secs < 0;
    const qint64 a = negative ? -secs : secs;
    QString s;
    if (a >= 3600) {
        s = QStringLiteral("%1:%2:%3")
                .arg(a / 3600)
                .arg((a % 3600) / 60, 2, 10, QLatin1Char('0'))
                .arg(a % 60, 2, 10, QLatin1Char('0'));
    } else {
        s = formatMinSec(a);
    }
    // if (negative)
    //     s.prepend(QLatin1Char('-'));
    // else if (withSign && a > 0)
    //     s.prepend(QLatin1Char('+'));
    return s;
}

// Positional "a:b:c" -> a*3600 + b*60 + c (or "b:c", or "c"). Fields may
// overflow and are normalised, so "00:70" is 70 s (01:10) and "1:75" is 135 s.
// Returns -1 if a field is not a non-negative integer or there are too many fields.
inline qint64 parseFields(const QString &text, int maxFields)
{
    const QStringList parts = text.trimmed().split(QLatin1Char(':'));
    if (parts.isEmpty() || parts.size() > maxFields)
        return -1;
    qint64 total = 0;
    for (const QString &part : parts) {
        bool ok = false;
        const int v = part.trimmed().toInt(&ok);
        if (!ok || v < 0)
            return -1;
        total = total * 60 + v;
    }
    return total;
}

// Accepts "ss", "mm:ss" or "h:mm:ss" (overflowing fields are normalised).
// Returns seconds, or -1 if the text is not a valid duration up to 24 h.
inline int parseDuration(const QString &text)
{
    const qint64 total = parseFields(text, 3);
    if (total < 0 || total > 24 * 3600)
        return -1;
    return int(total);
}

// Accepts "H:mm:ss" or "H:mm" (overflowing fields are normalised, so
// "17:70:00" is 18:10:00). Returns an invalid QTime if not within one day.
inline QTime parseClock(const QString &text)
{
    const QString t = text.trimmed();
    const int fields = int(t.count(QLatin1Char(':'))) + 1;
    if (fields < 2 || fields > 3)
        return {};
    qint64 secs = parseFields(t, 3);
    if (secs < 0)
        return {};
    if (fields == 2) // H:mm
        secs *= 60;
    if (secs >= 24 * 3600)
        return {};
    return QTime(0, 0).addSecs(int(secs));
}

inline QString formatClock(const QTime &time)
{
    return time.toString(QStringLiteral("HH:mm:ss"));
}

} // namespace TimeUtil
