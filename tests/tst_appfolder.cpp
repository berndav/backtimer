#include <QTemporaryDir>
#include <QTest>

#include "appfolder.h"

// ~/Documents/Backtimer set-up: created once, with the example; never refilled.
class TestAppFolder : public QObject
{
    Q_OBJECT

private slots:
    void createsTheFolderWithTheExample()
    {
        QTemporaryDir tmp;
        const QString example = tmp.filePath(QStringLiteral("Example.rundown"));
        QFile f(example);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("<show/>");
        f.close();
        QFile::setPermissions(example, QFileDevice::ReadOwner); // like a resource

        const QString folder = tmp.filePath(QStringLiteral("Documents/Backtimer"));
        QCOMPARE(AppFolder::ensure(folder, example), AppFolder::Created);
        const QString copy = folder + QStringLiteral("/Example.rundown");
        QVERIFY(QFile::exists(copy));
        QVERIFY(QFileInfo(copy).isWritable());

        // Deleted by the user: not brought back while the folder exists.
        QVERIFY(QFile::remove(copy));
        QCOMPARE(AppFolder::ensure(folder, example), AppFolder::Existed);
        QVERIFY(!QFile::exists(copy));
    }
};

QTEST_GUILESS_MAIN(TestAppFolder)
#include "tst_appfolder.moc"
