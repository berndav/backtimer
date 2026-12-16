#include <QTest>

#include "sessionlog.h"

// The pure parts of SessionLog: which messages go in the file, how a line
// looks, and the file name.
class TestSessionLog : public QObject
{
    Q_OBJECT

private slots:
    void recordsOwnCategoriesAtEveryLevel()
    {
        QVERIFY(SessionLog::shouldRecord(QtInfoMsg, "backtimer.action"));
        QVERIFY(SessionLog::shouldRecord(QtDebugMsg, "backtimer.ntp"));
        QVERIFY(SessionLog::shouldRecord(QtInfoMsg, "backtimer.tc"));
    }

    void recordsWarningsFromAnywhere()
    {
        QVERIFY(SessionLog::shouldRecord(QtWarningMsg, "qml"));
        QVERIFY(SessionLog::shouldRecord(QtCriticalMsg, "default"));
        QVERIFY(SessionLog::shouldRecord(QtWarningMsg, nullptr));
    }

    void skipsOtherChatter()
    {
        QVERIFY(!SessionLog::shouldRecord(QtInfoMsg, "qt.multimedia.ffmpeg"));
        QVERIFY(!SessionLog::shouldRecord(QtDebugMsg, "default"));
        QVERIFY(!SessionLog::shouldRecord(QtInfoMsg, "backtimerx"));
    }

    void formatsALine()
    {
        const QDateTime when(QDate(2026, 12, 16), QTime(18, 2, 13, 250));
        QCOMPARE(SessionLog::formatLine(when, QtInfoMsg, "backtimer.action", QStringLiteral("Start")),
                 QStringLiteral("2026-12-16 18:02:13.250  INFO   action  Start"));
        QCOMPARE(SessionLog::formatLine(when, QtWarningMsg, "qml", QStringLiteral("oops")),
                 QStringLiteral("2026-12-16 18:02:13.250  WARN   qml     oops"));
        QCOMPARE(SessionLog::formatLine(when, QtCriticalMsg, nullptr, QStringLiteral("x")),
                 QStringLiteral("2026-12-16 18:02:13.250  ERROR  default  x"));
    }

    void namesTheFileWithoutColons()
    {
        const QDateTime started(QDate(2026, 12, 16), QTime(9, 5, 7));
        QCOMPARE(SessionLog::fileNameFor(started), QStringLiteral("Backtimer 2026-12-16 09.05.07.log"));
    }
};

QTEST_GUILESS_MAIN(TestSessionLog)
#include "tst_sessionlog.moc"
