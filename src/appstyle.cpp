#include "appstyle.h"
#include "sessionlog.h"

#include <QCoreApplication>
#include <QJSEngine>
#include <QQuickStyle>
#include <QSettings>

namespace {
const QString kStyleKey = QStringLiteral("appearance/style");
const QString kDefault = QStringLiteral("Fusion");
} // namespace

AppStyle::AppStyle(QObject *parent)
    : QObject(parent)
    , m_current(saved())
    , m_chosen(m_current)
{
}

AppStyle *AppStyle::instance()
{
    static AppStyle *style = new AppStyle(QCoreApplication::instance());
    return style;
}

AppStyle *AppStyle::create(QQmlEngine *, QJSEngine *)
{
    AppStyle *style = instance();
    QJSEngine::setObjectOwnership(style, QJSEngine::CppOwnership);
    return style;
}

QStringList AppStyle::styles()
{
    // Built into Qt Quick Controls and available on every platform.
    return { QStringLiteral("Basic"), QStringLiteral("Fusion"), QStringLiteral("Imagine"),
             QStringLiteral("Material"), QStringLiteral("Universal") };
}

QString AppStyle::saved()
{
    const QString style = QSettings().value(kStyleKey, kDefault).toString();
    return styles().contains(style) ? style : kDefault;
}

void AppStyle::apply()
{
    const QString style = instance()->current();
    // Dark variants, to match the app's dark palette (Fusion and Basic follow the palette).
    qputenv("QT_QUICK_CONTROLS_MATERIAL_THEME", "Dark");
    qputenv("QT_QUICK_CONTROLS_UNIVERSAL_THEME", "Dark");
    QQuickStyle::setStyle(style);
    qCInfo(lcApp).noquote() << "Style:" << style;
}

void AppStyle::setChosen(const QString &style)
{
    if (style == m_chosen || !styles().contains(style))
        return;
    qCInfo(lcAction).noquote() << "Style:" << m_chosen << "->" << style << "(from the next start)";
    m_chosen = style;
    QSettings().setValue(kStyleKey, style);
    emit chosenChanged();
}

void AppStyle::requestRestart()
{
    qCInfo(lcAction) << "Restart to change style";
    m_restart = true;
    emit restartAsked();
}

void AppStyle::cancelRestart()
{
    if (!m_restart)
        return;
    qCInfo(lcAction) << "Restart cancelled";
    m_restart = false;
}
