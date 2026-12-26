// Themes in layout files. read TEXT: the colours in one. write SEED: one with made-up colours and a font.
#include <gui/theme/fytheme.h>
#include <QDataStream>
#include <QGuiApplication>
#include <QIODevice>
#include <QRandomGenerator>
#include <cstdio>
using namespace Fooyin;
int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app{argc, argv};
    FyTheme t; QByteArray data;
    if(QByteArray{argv[1]} == "write") {
        QRandomGenerator r{quint32(atoi(argv[2]))};
        t.name = r.bounded(2) ? QString::fromUtf8("Ünï 🎵") : QString{};
        for(int i = r.bounded(30); i > 0; --i) t.colours[{QPalette::ColorRole(r.bounded(22)), QPalette::ColorGroup(QList<int>{0, 1, 2, 5}[r.bounded(4)])}] = QColor(r.bounded(256), r.bounded(256), r.bounded(256), r.bounded(3) ? 255 : r.bounded(256));
        if(r.bounded(2)) t.fonts[QString{}] = QFont{"Serif", 12};
        QDataStream s{&data, QIODevice::WriteOnly}; s.setVersion(QDataStream::Qt_6_0); s << t;
        std::printf("%s", data.toBase64().constData());
    }
    else {
        data = QByteArray::fromBase64(argv[2]);
        QDataStream s{&data, QIODevice::ReadOnly}; s.setVersion(QDataStream::Qt_6_0); s >> t;
        if(s.status() != QDataStream::Ok) { std::printf("wrong\n"); return 0; }
    }
    std::printf("\n%s\n", t.name.toUtf8().constData());
    QStringList all; for(auto i = t.colours.cbegin(); i != t.colours.cend(); ++i) all << QString("%1.%2=%3").arg(int(i.key().group)).arg(int(i.key().role)).arg(i.value().rgba(), 8, 16, QChar('0'));
    all.sort(); std::printf("%s\n", all.join(' ').toUtf8().constData());
}
