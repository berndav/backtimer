#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "rundownmodel.h"

// The .rundown file format: extension, version attribute, older and newer files.
class TestRundownFile : public QObject
{
    Q_OBJECT

    static QString write(const QTemporaryDir &dir, const QString &name, const QByteArray &xml)
    {
        const QString path = dir.filePath(name);
        QFile f(path);
        if (f.open(QIODevice::WriteOnly))
            f.write(xml);
        return path;
    }

private slots:
    void saveAsAddsRundownExtensionAndVersion()
    {
        QTemporaryDir dir;
        RundownModel model;
        QVERIFY(model.saveAs(QUrl::fromLocalFile(dir.filePath(QStringLiteral("Show")))));
        QCOMPARE(model.filePath(), dir.filePath(QStringLiteral("Show.rundown")));
        QFile f(model.filePath());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("<show version=\"1\""));
    }

    void opensOldXmlWithoutVersion()
    {
        QTemporaryDir dir;
        const QString path = write(dir, QStringLiteral("old.xml"),
            "<?xml version=\"1.0\"?><show start=\"18:00:00\" end=\"18:30:00\">"
            "<item number=\"1\" length=\"00:30\">Titles</item></show>");
        RundownModel model;
        QVERIFY(model.loadFile(path));
        QCOMPARE(model.count(), 1);
        QVERIFY(model.loadWarning().isEmpty());
    }

    void warnsAboutANewerFormat()
    {
        QTemporaryDir dir;
        const QString path = write(dir, QStringLiteral("new.rundown"),
            "<?xml version=\"1.0\"?><show version=\"2\" start=\"18:00:00\" end=\"18:30:00\">"
            "<item number=\"1\" length=\"00:30\">Titles</item><futureThing/></show>");
        RundownModel model;
        QVERIFY(model.loadFile(path)); // still opens what it can
        QCOMPARE(model.count(), 1);
        QVERIFY(model.loadWarning().contains(QStringLiteral("newer version")));
    }
};

QTEST_GUILESS_MAIN(TestRundownFile)
#include "tst_rundownfile.moc"
