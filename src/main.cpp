#include <QColor>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "appfolder.h"
#include "openrequests.h"
#include "sessionlog.h"

static QPalette darkPalette()
{
    const QColor window(0x1c, 0x1f, 0x23);
    const QColor base(0x15, 0x17, 0x1a);
    const QColor text(0xe8, 0xea, 0xed);
    const QColor disabled(0x6b, 0x72, 0x7b);

    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, QColor(0x20, 0x24, 0x29));
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, QColor(0x2a, 0x2f, 0x35));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::Highlight, QColor(0x3d, 0x7b, 0xd9));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::ToolTipBase, QColor(0x2a, 0x2f, 0x35));
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    return p;
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_MACOS
    // Qt Multimedia's own macOS back end (AVFoundation / Core Audio) is all the
    // LTC audio input needs; without this Qt picks FFmpeg, which adds ~36 MB of
    // libraries to the app and loads them when audio devices are listed.
    if (!qEnvironmentVariableIsSet("QT_MEDIA_BACKEND"))
        qputenv("QT_MEDIA_BACKEND", "darwin");
#endif
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Backtimer"));
    QGuiApplication::setOrganizationName(QStringLiteral("Backtimer"));
    QGuiApplication::setApplicationVersion(QStringLiteral(BACKTIMER_VERSION));

    // Session log first, so it records everything from here to quit.
    SessionLog::instance()->begin();

    // ~/Documents/Backtimer: the default folder for rundowns (with the example
    // rundown the first time).
    switch (AppFolder::ensure(AppFolder::path(), QStringLiteral(":/examples/Example.rundown"))) {
    case AppFolder::Created:
        qCInfo(lcApp).noquote() << "Created" << AppFolder::path() << "with Example.rundown";
        break;
    case AppFolder::Failed:
        qCWarning(lcApp).noquote() << "Could not create" << AppFolder::path();
        break;
    case AppFolder::Existed:
        break;
    }

    // Seven-segment font for timecode ("DSEG7 Classic").
    if (QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/DSEG7Classic-Bold.ttf")) < 0)
        qWarning("Could not load the seven-segment timecode font");

    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    QGuiApplication::setPalette(darkPalette());

    OpenRequests::instance(); // listen for Finder's "open this file" from the start
    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("Backtimer", "Main");

    return app.exec();
}
