// embedded TYPE FILE: writes the picture inside a music file. TYPE is 0 for the front, 1 for the back and 2 for the artist.
// nearby TYPE FILE: the path of the picture next to it.
// pixels FILE: a picture's width, height and RGBA rows.
// put JOBS: changes pictures. A job is `TYPE|PICTURE|FILE`, where no PICTURE takes it out.
#include "core/engine/input/taglibparser.h"
#include <core/engine/audioinput.h>
#include <core/scripting/scriptparser.h>
#include <core/scripting/scriptregistry.h>
#include <core/track.h>
#include <utils/fileutils.h>
#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <cstdio>
using namespace Fooyin;
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    const QByteArray what = argv[1];
    if(what == "pixels") {
        const QImage image = QImageReader{QString::fromLocal8Bit(argv[2])}.read().convertToFormat(QImage::Format_RGBA8888);
        std::printf("%d %d\n", image.width(), image.height());
        for(int y = 0; y < image.height(); ++y) std::fwrite(image.constScanLine(y), 1, size_t(image.width()) * 4, stdout);
        return 0;
    }
    if(what == "put") {
        QFile jobs{QString::fromLocal8Bit(argv[2])};
        jobs.open(QIODevice::ReadOnly);
        for(const QString& job : QString::fromUtf8(jobs.readAll()).split('\n', Qt::SkipEmptyParts)) {
            const QStringList parts = job.split('|');
            CoverImage image;
            if(!parts[1].isEmpty()) { QFile f{parts[1]}; f.open(QIODevice::ReadOnly); image = {parts[1].endsWith("jpg") ? "image/jpeg" : parts[1].endsWith("png") ? "image/png" : parts[1].endsWith("gif") ? "image/gif" : "image/webp", f.readAll()}; }
            QFile f{parts[2]}; f.open(QIODevice::ReadWrite);
            AudioSource s; s.filepath = parts[2]; s.device = &f;
            TagLibReader r; Track t{parts[2]};
            TrackCovers covers; covers.emplace(static_cast<Track::Cover>(parts[0].toInt()), image);
            std::printf("%d\n", r.init(s) && r.writeCover(s, t, covers, {}));
        }
        return 0;
    }
    const auto type = static_cast<Track::Cover>(atoi(argv[2]));
    const QString path = QString::fromLocal8Bit(argv[3]);
    TagLibReader reader;
    QFile file{path};
    file.open(QIODevice::ReadOnly);
    AudioSource source;
    source.filepath = path;
    source.device = &file;
    Track track{path};
    if(!reader.init(source)) { std::fprintf(stderr, "can't open\n"); return 0; }
    if(what == "embedded") {
        const QByteArray data = reader.readCover(source, track, type);
        std::fwrite(data.constData(), 1, size_t(data.size()), stdout);
        return 0;
    }
    reader.readTrack(source, track);
    // As in findDirectoryCover, with the default paths.
    const QStringList places[] = {{"%path%/folder.*", "%path%/cover.*", "%path%/front.*", "%path%/../Artwork/folder.*"}, {"%path%/back.*"}, {"%path%/artist.*", "%path%/%albumartist%.*"}};
    ScriptRegistry registry; registry.finalise();
    ScriptParser parser{&registry};
    for(const QString& place : places[atoi(argv[2])])
        for(const QString& found : Utils::File::filesFromWildcardPath(parser.evaluate(place, track)))
            if(QImageReader{found}.canRead()) { std::printf("%s\n", found.toUtf8().constData()); return 0; }
    return 0;
}
