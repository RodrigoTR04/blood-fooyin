// tree SCRIPTS TRACKS: the library tree that each script (ending with 0x1e) makes, a line for each node. TRACKS is as for
// eval.cpp, and the library is in /m. It's built with src/gui/librarytree/librarytreepopulator.cpp and what that needs.
#include <core/library/libraryinfo.h>
#include <core/scripting/scriptregistry.h>
#include <core/track.h>
#include <gui/librarytree/librarytreepopulator.h>
#include <utils/stringcollator.h>
#include <QFile>
#include <QGuiApplication>
#include <algorithm>
#include <cstdio>
using namespace Fooyin;
static QByteArray read(const char* path) { QFile f{QString::fromLocal8Bit(path)}; return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{}; }
static TrackList tracks(const char* path)
{
    TrackList out;
    for(const QString& block : QString::fromUtf8(read(path)).split("\n\n", Qt::SkipEmptyParts)) {
        QMap<QString, QStringList> v;
        for(const QString& line : block.split('\n', Qt::SkipEmptyParts)) { const auto i = line.indexOf('='); v[line.left(i)] << line.mid(i + 1); }
        const auto one = [&](const char* n) { return v.value(QString::fromLatin1(n)).value(0); };
        Track t{one("path")};
        t.setTitle(one("title")); t.setArtists(v["artist"]); t.setAlbum(one("album")); t.setAlbumArtists(v["albumartist"]); t.setGenres(v["genre"]);
        t.setDate(one("date")); t.setTrackNumber(one("track")); t.setDiscNumber(one("disc")); t.setDuration(one("duration").toULongLong());
        t.setId(int(out.size())); t.setLibraryId(1);
        out.push_back(t);
    }
    return out;
}
int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app{argc, argv};
    ScriptRegistry::instance().finalise();
    const TrackList all = tracks(argv[3]);
    LibraryInfoMap libraries;
    LibraryInfo info; info.name = "m"; info.path = "/m"; info.id = 1; libraries.emplace(1, info);
    StringCollator collator;
    for(const QByteArray& rec : read(argv[2]).split('\x1e')) {
        LibraryTreePopulator p;
        PendingTreeDataPtr data;
        QObject::connect(&p, &LibraryTreePopulator::populated, &p, [&data](const PendingTreeDataPtr& d) { data = d; }, Qt::DirectConnection);
        LibraryTreePopulationContext cx; cx.libraries = libraries; cx.stopToken = p.prepareWork();
        LibraryTreeGrouping g; g.script = QString::fromUtf8(rec);
        p.run(g, all, cx, LibraryTreePopulator::PopulationMode::Atomic);
        QByteArray out;
        const auto show = [&](const auto& self, const Md5Hash& key, int depth) -> void {
            auto children = data->nodes[key];
            std::ranges::stable_sort(children, [&](const Md5Hash& a, const Md5Hash& b) { return collator.compare(data->items.at(a).sortTitle(), data->items.at(b).sortTitle()) < 0; });
            for(const auto& c : children) {
                const auto& item = data->items.at(c);
                QStringList ids;
                for(const auto& t : item.tracks()) ids << QString::number(t.id());
                out += QByteArray::number(depth) + ' ' + item.title().toUtf8() + ' ' + ids.join(',').toUtf8() + '\n';
                self(self, c, depth + 1);
            }
        };
        if(data) show(show, {}, 0);
        out += '\x1e';
        std::fwrite(out.constData(), 1, out.size(), stdout);
    }
}
