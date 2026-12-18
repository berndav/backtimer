// Renders an SVG to a PNG of the given size (used by icons/make_icns.sh).
//   svgrender in.svg out.png size
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    const QStringList a = app.arguments();
    if (a.size() != 4) {
        qWarning("usage: svgrender in.svg out.png size");
        return 2;
    }
    QSvgRenderer svg(a[1]);
    if (!svg.isValid())
        return 1;
    const int size = a[3].toInt();
    QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    svg.render(&p);
    p.end();
    return img.save(a[2]) ? 0 : 1;
}
