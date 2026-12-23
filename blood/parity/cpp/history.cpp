// hash TRACKS: each track's hash.
// stats EXPORT FIRST LAST: the statistics of an exported history between two days since the epoch.
// rewrite EXPORT: reads an export and writes it again.
// merge DATABASE TRACKS FILES...: imports each file into a new database, then exports it.
// match TRACKS PATHS: which track each path on a phone is a copy of.
#include "core/playhistory/playhistoryimport.h"
#include <core/playhistory/playhistorystats.h>
#include <core/track.h>
#include <core/playhistory/playhistory.h>
#include <utils/database/dbconnectionhandler.h>
#include <utils/database/dbconnectionpool.h>
#include <utils/database/dbconnectionprovider.h>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QCoreApplication>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
static QString read(const char* path) { QFile f{QString::fromLocal8Bit(path)}; return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString{}; }
static TrackList tracks(const char* path)
{
    TrackList out;
    for(const QString& block : read(path).split("\n\n", Qt::SkipEmptyParts)) {
        QMap<QString, QStringList> v;
        for(const QString& line : block.split('\n', Qt::SkipEmptyParts)) { const auto i = line.indexOf('='); v[line.left(i)] << line.mid(i + 1); }
        Track t{v["path"].value(0)};
        t.setTitle(v["title"].value(0)); t.setArtists(v["artist"]); t.setAlbum(v["album"].value(0));
        t.setTrackNumber(v["track"].value(0)); t.setDiscNumber(v["disc"].value(0)); t.setId(int(out.size())); t.generateHash();
        out.push_back(t);
    }
    return out;
}
static void put(const QString& s) { std::printf("%s\n", s.toUtf8().constData()); }
static qint64 dayOf(qint64 ms) { return QDate(1970, 1, 1).daysTo(QDateTime::fromMSecsSinceEpoch(ms).date()); }
static qint64 dayOf(QDate d) { return QDate(1970, 1, 1).daysTo(d); }
static QString text(const PlayHistoryStatsTrack& t, qint64 at) { return QString("%1|%2|%3|%4|%5|%6|%7").arg(t.hash, t.title, t.artist, t.album).arg(t.count).arg(at).arg(t.days); }
template <typename C> static void counts(const char* name, const C& c) { QStringList l; for(int n : c) l << QString::number(n); put(QString("%1 %2").arg(name, l.join(' '))); }
static void ranks(const char* name, const std::vector<PlayHistoryStatsRank>& r) { QStringList l; for(const auto& x : r) l << QString("%1:%2").arg(x.key).arg(x.count); put(QString("%1 %2").arg(name, l.join(';'))); }
static int merge(int argc, char** argv)
{
    DbConnection::DbParams params;
    params.type = "QSQLITE"; params.filePath = argv[2];
    auto pool = DbConnectionPool::create(params, "merge");
    const DbConnectionHandler handler{pool};
    for(const char* sql : {
            "CREATE TABLE Settings (Name TEXT PRIMARY KEY, Value TEXT)",
            "INSERT INTO Settings VALUES ('PlayHistory/DeviceID', 'dev-1'), ('PlayHistory/DeviceName', 'Here')",
            "CREATE TABLE PlayHistory (EntryID INTEGER PRIMARY KEY AUTOINCREMENT, Timestamp INTEGER NOT NULL, Hash TEXT NOT NULL, Title TEXT, Artists TEXT, Album TEXT, AlbumArtists TEXT, Genres TEXT, Composers TEXT, Year INTEGER DEFAULT 0, Duration INTEGER DEFAULT 0, Bitrate INTEGER DEFAULT 0, Lossless INTEGER DEFAULT -1, CountedAfter INTEGER DEFAULT -1, CountedAt INTEGER DEFAULT -1, SourceID INTEGER DEFAULT 0, Origin TEXT DEFAULT '')",
            "CREATE INDEX PlayHistoryTimestampIndex ON PlayHistory(Timestamp)",
            "CREATE TABLE PlayHistorySources (SourceID INTEGER PRIMARY KEY AUTOINCREMENT, Kind TEXT NOT NULL, DeviceID TEXT NOT NULL, Name TEXT, LastImported INTEGER DEFAULT 0, MergedInto INTEGER DEFAULT 0, UNIQUE(Kind, DeviceID))"}) {
        QSqlQuery q{DbConnectionProvider{pool}.db()};
        if(!q.exec(sql)) { std::fprintf(stderr, "%s\n", qPrintable(q.lastError().text())); return 1; }
    }
    PlayHistory history{pool};
    const TrackList library = tracks(argv[3]);
    for(int i = 4; i < argc; ++i) {
        const auto r = history.importFile(argv[i], "Phone", library).result();
        if(!r.succeeded()) { std::printf("%d refused\n", i - 4); continue; }
        std::printf("%d added %d duplicates %d unmatched %d invalid %d devices %s missing %s\n", i - 4, r.added, r.duplicates, r.unmatched, r.invalid, qPrintable(r.devices.join(';')), qPrintable(r.unmatchedTracks.join(';')));
    }
    const QString out = QString{argv[2]} + ".json", error = history.exportFile(out).result();
    put(error.isEmpty() ? read(qPrintable(out)) : error);
    return 0;
}
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    const QByteArray what = argv[1];
    if(what == "merge") return merge(argc, argv);
    if(what == "hash") { for(const auto& t : tracks(argv[2])) put(t.hash()); return 0; }
    if(what == "match") {
        const PlayHistoryImport::TrackMatcher m{tracks(argv[2])};
        for(const QString& p : read(argv[3]).split('\n', Qt::SkipEmptyParts)) { const Track* t = m.match(p); std::printf("%d\n", t ? t->id() : -1); }
        return 0;
    }
    const auto e = PlayHistoryImport::readFooyin(QString::fromLocal8Bit(argv[2]));
    if(!e) { put("bad file"); return 0; }
    if(what == "rewrite") { std::printf("%d %s\n", e->invalid, PlayHistoryImport::writeFooyin(*e).constData()); return 0; }
    const QDate first = QDate(1970, 1, 1).addDays(atoi(argv[3])), last = QDate(1970, 1, 1).addDays(atoi(argv[4]));
    const qint64 from = first.startOfDay().toMSecsSinceEpoch(), to = last.addDays(1).startOfDay().toMSecsSinceEpoch();
    PlayHistoryData d; PlayHistoryStatsOptions o;
    for(const auto& l : e->listens) {
        if(!d.oldestTimestamp) d.oldestTimestamp = l.timestamp;
        if(!d.firstListenByHash.contains(l.hash)) d.firstListenByHash[l.hash] = l.timestamp;
        for(const auto& a : l.artists) if(!d.firstListenByArtist.contains(a)) d.firstListenByArtist[a] = l.timestamp;
        if(l.timestamp < from) d.lastListenBeforeByHash[l.hash] = l.timestamp; else if(l.timestamp < to) d.entries.push_back(l);
        // Every other track is still in the library.
        if(l.hash.back().unicode() % 2) { o.libraryTracks.insert(l.hash); if(!l.albumKey().isEmpty()) o.albumTracks[l.albumKey()].insert(l.hash); }
    }
    const auto s = computePlayHistoryStats(d, first, last, o);
    std::printf("days %lld %lld total %d active %d tracks %d library %d seconds %lld\n", dayOf(s.firstDay), dayOf(s.lastDay), s.totalListens, s.daysWithListens, s.uniqueTracks, s.libraryTracksHeard, s.listenSeconds);
    counts("perday", s.listensPerDay); counts("hours", s.hours); counts("weekdays", s.weekdays); counts("months", s.months); counts("weekhours", s.weekHours); counts("bitrates", s.bitrateBuckets);
    const char* names[] = {"genres", "artists", "albumartists", "composers", "albums"};
    for(int i = 0; i < 5; ++i) { const auto& c = s.categories[i]; ranks(names[i], c.top); std::printf("%s %d %d\n", names[i], c.otherListens, c.unique); }
    for(const auto& t : s.topTracks) put("top " + text(t, 0));
    for(const auto& t : s.newTracksTop) put("new " + text(t, t.timestamp));
    for(const auto& t : s.obsessions) put("obsession " + text(t, dayOf(t.timestamp)));
    for(const auto& t : s.rediscoveries) put("again " + text(t, 0));
    if(s.oldestFavourite) put("favourite " + text(*s.oldestFavourite, s.oldestFavourite->timestamp));
    if(s.longestTrackStreak) put("streak " + text(*s.longestTrackStreak, dayOf(s.longestTrackStreak->timestamp)));
    std::printf("newtracks %d newartists %d\n", s.newTracks, s.newArtists); ranks("newartists", s.newArtistsTop); ranks("decades", s.decades);
    if(s.longestSession) std::printf("session %lld %lld %d\n", s.longestSession->startMs, s.longestSession->endMs, s.longestSession->listens);
    std::printf("streaks %d %lld %d peak %lld %d\n", s.longestStreak ? s.longestStreak->days : 0, s.longestStreak ? dayOf(s.longestStreak->endDay) : 0, s.currentStreak, dayOf(s.peakDay), s.peakDayListens);
    std::printf("repeats %d once %d heavy %d lossless %d lossy %d minutes %d %d\n", s.repeatListens, s.oneTimeTracks, s.heavyRotationTracks, s.losslessListens, s.lossyListens, s.avgFirstMinute, s.avgLastMinute);
    for(const auto& a : s.completedAlbums) put(QString("completed %1|%2|%3").arg(a.name).arg(a.tracks).arg(a.listens));
}
