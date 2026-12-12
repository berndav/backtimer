#include <QTest>

#include "timecode.h"
#include "timecodetracker.h"

using Timecode::Label;

namespace {

// Feeds `count` consecutive frames starting at `start`, at `fps` real frames per
// second, beginning at time `t` (ns). Returns the time just after the last frame.
qint64 feedRun(TimecodeTracker &tracker, Label start, int nominal, bool drop, double fps,
               int count, qint64 t, bool *jumped = nullptr)
{
    const qint64 first = Timecode::toFrameCount(start, nominal, drop);
    for (int i = 0; i < count; ++i) {
        const qint64 now = t + qint64(i * 1e9 / fps);
        const auto changes = tracker.feed(Timecode::fromFrameCount(first + i, nominal, drop), drop, now);
        if (jumped && changes.jumped)
            *jumped = true;
    }
    return t + qint64((count - 1) * 1e9 / fps);
}

} // namespace

class TstTimecode : public QObject
{
    Q_OBJECT

private slots:
    void dropFrameKnownValues()
    {
        QCOMPARE(Timecode::toFrameCount({0, 1, 0, 2}, 30, true), 1800);
        QCOMPARE(Timecode::toFrameCount({0, 10, 0, 0}, 30, true), 17982);
        QCOMPARE(Timecode::fromFrameCount(1800, 30, true), (Label{0, 1, 0, 2}));
        QCOMPARE(Timecode::fromFrameCount(1799, 30, true), (Label{0, 0, 59, 29}));
        QCOMPARE(Timecode::fromFrameCount(17982, 30, true), (Label{0, 10, 0, 0}));
        QVERIFY(!Timecode::isValid({0, 1, 0, 0}, 30, true));
        QVERIFY(Timecode::isValid({0, 10, 0, 0}, 30, true));
        QCOMPARE(Timecode::format({1, 2, 3, 4}), QStringLiteral("01:02:03:04"));
    }

    void roundTripWholeDay_data()
    {
        QTest::addColumn<int>("nominal");
        QTest::addColumn<bool>("drop");
        QTest::newRow("24") << 24 << false;
        QTest::newRow("25") << 25 << false;
        QTest::newRow("30 NDF") << 30 << false;
        QTest::newRow("30 DF") << 30 << true;
    }

    void roundTripWholeDay()
    {
        QFETCH(int, nominal);
        QFETCH(bool, drop);
        const qint64 perDay = Timecode::framesPerDay(nominal, drop);
        for (qint64 n = 0; n < perDay; ++n) {
            const Label l = Timecode::fromFrameCount(n, nominal, drop);
            if (!Timecode::isValid(l, nominal, drop) || Timecode::toFrameCount(l, nominal, drop) != n)
                QFAIL(qPrintable(QStringLiteral("frame %1 -> %2").arg(n).arg(Timecode::format(l))));
        }
        QCOMPARE(Timecode::fromFrameCount(perDay, nominal, drop), (Label{0, 0, 0, 0}));
    }

    void detectsRate_data()
    {
        QTest::addColumn<int>("nominal");
        QTest::addColumn<bool>("drop");
        QTest::addColumn<double>("fps");
        QTest::addColumn<bool>("pulldown");
        QTest::newRow("23.976") << 24 << false << 24000.0 / 1001 << true;
        QTest::newRow("24") << 24 << false << 24.0 << false;
        QTest::newRow("25") << 25 << false << 25.0 << false;
        QTest::newRow("29.97 DF") << 30 << true << 30000.0 / 1001 << true;
        QTest::newRow("29.97 NDF") << 30 << false << 30000.0 / 1001 << true;
        QTest::newRow("30") << 30 << false << 30.0 << false;
    }

    void detectsRate()
    {
        QFETCH(int, nominal);
        QFETCH(bool, drop);
        QFETCH(double, fps);
        QFETCH(bool, pulldown);

        TimecodeTracker tracker;
        // Start mid-second (and, for DF, just before a dropped minute).
        const Label start{10, 0, 58, 10};
        const qint64 end = feedRun(tracker, start, nominal, drop, fps, int(fps * 14), 0);

        QCOMPARE(tracker.status(), TimecodeTracker::Locked);
        QCOMPARE(tracker.nominalRate(), nominal);
        QCOMPARE(tracker.dropFrame(), drop);
        QCOMPARE(tracker.pulldown(), pulldown);
        const qint64 last = Timecode::toFrameCount(start, nominal, drop) + int(fps * 14) - 1;
        QCOMPARE(tracker.labelAt(end), Timecode::fromFrameCount(last, nominal, drop));
    }

    void locksWithinTwoSeconds()
    {
        TimecodeTracker tracker;
        feedRun(tracker, {9, 0, 0, 20}, 25, false, 25, 2 * 25, 0);
        QCOMPARE(tracker.status(), TimecodeTracker::Locked);
        QCOMPARE(tracker.nominalRate(), 25);
    }

    void freewheelsAndRelocks()
    {
        TimecodeTracker tracker;
        bool jumped = false;
        const qint64 last = feedRun(tracker, {12, 0, 0, 0}, 25, false, 25, 3 * 25, 0, &jumped);
        QVERIFY(jumped);
        QCOMPARE(tracker.status(), TimecodeTracker::Locked);
        // Last frame fed: 12:00:02:24.

        // Signal stops: still locked just inside the timeout, freewheel after it.
        QVERIFY(!tracker.update(last + TimecodeTracker::LossTimeoutNs).status);
        QVERIFY(tracker.update(last + TimecodeTracker::LossTimeoutNs + 1).status);
        QCOMPARE(tracker.status(), TimecodeTracker::Freewheel);
        QVERIFY(tracker.hasTime());

        // Keeps counting at 25 fps from the last good frame.
        QCOMPARE(tracker.labelAt(last + 2'000'000'000), (Label{12, 0, 4, 24}));
        QCOMPARE(tracker.timeOfDayMsAt(last + 2'000'000'000), (12 * 3600 + 4) * 1000 + 960);

        // Input comes back 5 s later at a different time: relocks after 3 frames.
        jumped = false;
        const qint64 back = last + 5'000'000'000;
        tracker.feed({12, 1, 0, 0}, false, back);
        tracker.feed({12, 1, 0, 1}, false, back + 40'000'000);
        QCOMPARE(tracker.status(), TimecodeTracker::Freewheel);
        const auto changes = tracker.feed({12, 1, 0, 2}, false, back + 80'000'000);
        QVERIFY(changes.status);
        QVERIFY(changes.jumped);
        QCOMPARE(tracker.status(), TimecodeTracker::Locked);
        QCOMPARE(tracker.labelAt(back + 80'000'000), (Label{12, 1, 0, 2}));
    }

    void ignoresGlitchWhileLocked()
    {
        TimecodeTracker tracker;
        const qint64 last = feedRun(tracker, {8, 0, 0, 0}, 25, false, 25, 2 * 25 + 10, 0);
        // One bad frame, then the run carries on: no relock jump until 3 in sequence.
        tracker.feed({3, 3, 3, 3}, false, last + 40'000'000);
        QCOMPARE(tracker.labelAt(last + 40'000'000), (Label{8, 0, 2, 10}));
        QCOMPARE(tracker.status(), TimecodeTracker::Locked);
    }

    void wrapsAtMidnight()
    {
        TimecodeTracker tracker;
        const qint64 last = feedRun(tracker, {23, 59, 58, 0}, 25, false, 25, 2 * 25, 0);
        QCOMPARE(tracker.labelAt(last + 1'000'000'000), (Label{0, 0, 0, 24}));
    }
};

QTEST_APPLESS_MAIN(TstTimecode)
#include "tst_timecode.moc"
