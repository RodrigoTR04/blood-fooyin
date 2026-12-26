// A picture as a disc: FILE SIDE STYLE, where FILE has SIDE by SIDE pixels of four bytes and STYLE is 1 for a CD or 2 for a record.
#include "gui/artwork/discartwork.h"
#include <QFile>
#include <QGuiApplication>
#include <QPixmap>
#include <cstdio>
namespace Fooyin::Gui {
// It has the right size already.
QPixmap scaleArtworkPixmap(const QPixmap& pixmap, const QSize&, double, ArtworkScaling, Qt::Alignment) { return pixmap; }
}
int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app{argc, argv};
    QFile f{argv[1]}; if(!f.open(QIODevice::ReadOnly)) return 1;
    const QByteArray data = f.readAll(); const int side = atoi(argv[2]);
    const QImage image{reinterpret_cast<const uchar*>(data.constData()), side, side, side * 4, QImage::Format_RGBA8888};
    const QImage out = Fooyin::Gui::renderDiscArtwork(QPixmap::fromImage(image), {side, side}, 1.0, Fooyin::coverStyleFromInt(atoi(argv[3])), Qt::gray).toImage().convertToFormat(QImage::Format_RGBA8888);
    for(int y = 0; y < side; ++y) std::fwrite(out.constScanLine(y), 4, side, stdout);
}
