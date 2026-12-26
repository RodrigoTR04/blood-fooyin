// What each part of a text looks like by the marks in it. Texts in FILE have 0x1e between them.
#include <gui/scripting/scriptformatter.h>
#include <QFile>
#include <QGuiApplication>
#include <cstdio>
using namespace Fooyin;
int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app{argc, argv};
    if(QString{argv[1]} == "names") {
        for(const QString& n : QColor::colorNames()) std::printf("%s %06x\n", n.toUtf8().constData(), QColor::fromString(n).rgb() & 0xffffff);
        return 0;
    }
    QFile f{argv[1]}; if(!f.open(QIODevice::ReadOnly)) return 1;
    ScriptFormatter formatter;
    QFont font; font.setPointSize(10); font.setFamily("F");
    formatter.setBaseFont(font);
    for(const QByteArray& text : f.readAll().split('\x1e')) {
        const RichText r = formatter.evaluate(QString::fromUtf8(text));
        for(const auto& b : r.blocks) {
            const auto& x = b.format;
            const QColor c = x.colour.colour;
            std::printf("%d|%s|%d|%d|%d|%d|%d|%s|%s|%d|%s|%d\x1d", int(b.type), b.text.toUtf8().constData(), int(x.font.weight()), x.font.italic(), x.font.underline(), x.font.strikeOut(), x.font.pointSize(),
                        x.font.family().toUtf8().constData(), c.isValid() ? (c.name() + QString::number(c.alpha())).toUtf8().constData() : "", x.colour.alpha, x.link.toUtf8().constData(), int(x.alignment));
        }
        std::printf("%d\x1e", int(formatter.errors().size()));
    }
}
