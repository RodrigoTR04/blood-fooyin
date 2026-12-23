// filter SCRIPTS TRACKS: the rows of each filter (ending with 0x1e), a line for each with its tracks, in the order of each of
// its columns in turn. Columns have 0x1c between them, and are a script, another to sort by and one to group by, with 0x1d
// between those.
// TRACKS is as for eval.cpp. It's built with src/gui/filters/filterrows.cpp and what that needs.
#include <core/library/libraryinfo.h>
#include <core/scripting/scriptregistry.h>
#include <core/track.h>
#include <gui/filters/filterrows.h>
#include <utils/stringcollator.h>
#include <QFile>
#include <QGuiApplication>
#include <algorithm>
#include <cstdio>
using namespace Fooyin;
static QByteArray read(const char* path) { QFile f{QString::fromLocal8Bit(path)}; return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{}; }
int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app{argc, argv};
    ScriptRegistry::instance().finalise();
    TrackList all;
    for(const QString& block : QString::fromUtf8(read(argv[3])).split("\n\n", Qt::SkipEmptyParts)) {
        QMap<QString, QStringList> v;
        for(const QString& line : block.split('\n', Qt::SkipEmptyParts)) { const auto i = line.indexOf('='); v[line.left(i)] << line.mid(i + 1); }
        const auto one = [&](const char* n) { return v.value(QString::fromLatin1(n)).value(0); };
        Track t{one("path")};
        t.setTitle(one("title")); t.setArtists(v["artist"]); t.setAlbum(one("album")); t.setAlbumArtists(v["albumartist"]); t.setGenres(v["genre"]);
        t.setDate(one("date")); t.setTrackNumber(one("track")); t.setDiscNumber(one("disc")); t.setDuration(one("duration").toULongLong());
        t.setId(int(all.size())); t.setLibraryId(1);
        all.push_back(t);
    }
    LibraryInfoMap libraries;
    LibraryInfo info; info.name = "m"; info.path = "/m"; info.id = 1; libraries.emplace(1, info);
    StringCollator collator;
    for(const QByteArray& rec : read(argv[2]).split('\x1e')) {
        Filters::FilterColumnList columns;
        for(const QString& column : QString::fromUtf8(rec).split(QChar{0x1c})) {
            const auto own = column.split(QChar{0x1d});
            Filters::FilterColumn c; c.id = 0; c.name = "x"; c.field = own[0]; c.sortField = own.value(1); c.groupingField = own.value(2);
            columns.push_back(c);
        }
        const auto built = Filters::buildFilterRows(libraries, columns, all, {});
        QByteArray out;
        for(qsizetype by{0}; by < qsizetype(columns.size()); ++by) {
        auto rows = built;
        const auto key = [by](const auto& r) { return r.sortColumns.isEmpty() ? r.columns.value(by) : r.sortColumns.value(by); };
        std::ranges::stable_sort(rows, [&](const auto& a, const auto& b) { return collator.compare(key(a), key(b)) < 0; });
        for(const auto& r : rows) { QStringList ids; for(const auto& t : r.tracks) ids << QString::number(t.id()); out += r.columns.join(u'/').toUtf8() + ' ' + ids.join(',').toUtf8() + '\n'; }
        }
        out += '\x1e';
        std::fwrite(out.constData(), 1, out.size(), stdout);
    }
    return 0;
}
