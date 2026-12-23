// eval SCRIPTS TRACKS: what each script gives for each track.
// search SCRIPTS TRACKS: which tracks each search finds, in order.
// sort TRACKS SCRIPT: the order SCRIPT puts the tracks in.
#include <core/library/tracksort.h>
#include <core/scripting/scriptparser.h>
#include <core/scripting/scriptregistry.h>
#include <core/scripting/trackqueryfilter.h>
#include <core/track.h>
#include <QCoreApplication>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
static QByteArray read(const char* path) { QFile f{QString::fromLocal8Bit(path)}; return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{}; }
static TrackList tracks(const char* path)
{
    TrackList out;
    for(const QString& block : QString::fromUtf8(read(path)).split("\n\n", Qt::SkipEmptyParts)) {
        QMap<QString, QStringList> v; QStringList names;
        for(const QString& line : block.split('\n', Qt::SkipEmptyParts)) { const auto i = line.indexOf('='); v[line.left(i)] << line.mid(i + 1); if(!names.contains(line.left(i))) names << line.left(i); }
        const auto one = [&](const char* n) { return v.value(QString::fromLatin1(n)).value(0); };
        Track t{one("path")};
        t.setTitle(one("title")); t.setArtists(v["artist"]); t.setAlbum(one("album")); t.setAlbumArtists(v["albumartist"]); t.setGenres(v["genre"]);
        t.setComposers(v["composer"]); t.setPerformers(v["performer"]); t.setComment(one("comment")); t.setDate(one("date"));
        t.setTrackNumber(one("track")); if(v.contains("tracktotal")) t.setTrackTotal(one("tracktotal")); t.setDiscNumber(one("disc")); if(v.contains("disctotal")) t.setDiscTotal(one("disctotal"));
        t.setDuration(one("duration").toULongLong()); t.setBitrate(one("bitrate").toInt()); t.setSampleRate(one("samplerate").toInt());
        t.setChannels(one("channels").toInt()); t.setFileSize(one("filesize").toULongLong());
        for(const QString& n : names) if(n.startsWith("extra:")) t.addExtraTag(n.mid(6), v[n]);
        t.setId(int(out.size()));
        out.push_back(t);
    }
    return out;
}
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    ScriptRegistry registry; registry.finalise();
    const QByteArray what = argv[1];
    if(what == "sort") {
        TrackSorter sorter{LibraryInfoMap{}, &registry};
        for(const auto& t : sorter.calcSortTracks(QString::fromUtf8(argv[3]), tracks(argv[2]))) std::printf("%d ", t.id());
        return 0;
    }
    const TrackList all = tracks(argv[3]);
    ScriptParser parser{&registry};
    parser.setCacheLimit(1);
    TrackQueryFilter filter{ScriptSearchOptions{}, &registry};
    for(const QByteArray& rec : read(argv[2]).split('\x1e')) {
        const QString s = QString::fromUtf8(rec);
        if(what == "eval") {
            const auto script = parser.parse(s);
            for(const auto& t : all) { const QByteArray r = parser.evaluate(script, t).toUtf8(); std::fwrite(r.constData(), 1, r.size(), stdout); std::putchar('\x1d'); }
        }
        else for(const auto& t : filter.filter(s, all)) std::printf("%d ", t.id());
        std::putchar('\x1e');
    }
}
