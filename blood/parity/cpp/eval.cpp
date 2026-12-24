// eval SCRIPTS TRACKS: what each script gives for each track.
// output LINES TRACKS: what scripts say about the device. Lines have a track's gain and peak, its album's, which of them are
// used and how, two more gains, the volume, and the device's rate, channels and length of the buffer, with | between them.
// search SCRIPTS TRACKS: which tracks each search finds, in order.
// sort TRACKS SCRIPT: the order SCRIPT puts the tracks in.
// auto RECORDS TRACKS: the tracks of autoplaylists. Records are a query, a sort, 1 if it's kept sorted, and the tracks it
// had, with 0x1f between them.
// It needs -fno-access-control, since that part is private.
// problem RECORDS: what's wrong with a query and a sort. rule RECORDS: how the rule editor writes each query.
#include "core/engine/output/postprocessor/replaygainprocessor.h"
#include <core/library/tracksort.h>
#include <core/playlist/playlist.h>
#include <core/scripting/scriptparser.h>
#include <core/scripting/scriptregistry.h>
#include <core/scripting/trackqueryfilter.h>
#include <core/track.h>
#include <gui/autoplaylist/autoplaylistquery.h>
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
        t.setCodecProfile(one("profile")); t.setTool(one("tool")); t.setTagTypes(v["tagtype"]);
        t.setChannels(one("channels").toInt()); t.setFileSize(one("filesize").toULongLong());
        for(const QString& n : names) if(n.startsWith("extra:")) t.addExtraTag(n.mid(6), v[n]);
        t.setId(int(out.size()));
        out.push_back(t);
    }
    return out;
}
static QString output(ScriptParser& parser, const QString& line, const Track& about)
{
    const QStringList v = line.split('|');
    if(v.size() < 12) return {};
    Track t{"a.mp3"};
    if(!v[0].isEmpty()) t.setRGTrackGain(v[0].toFloat());
    if(!v[1].isEmpty()) t.setRGTrackPeak(v[1].toFloat());
    if(!v[2].isEmpty()) t.setRGAlbumGain(v[2].toFloat());
    if(!v[3].isEmpty()) t.setRGAlbumPeak(v[3].toFloat());
    using Mode = ReplayGainProcessor::SelectionMode;
    const auto processing = static_cast<Engine::RGProcessing>(v[4].toInt());
    ScriptPlaybackData playback;
    playback.playState = Player::PlayState::Playing;
    playback.outputInfo = {.format = AudioFormat{SampleFormat::F32, v[9].toInt(), v[10].toInt()}, .device = "default", .dsps = {"Skip Silence", "Equaliser"}, .dspPreset = "Mine", .volume = v[8].toDouble(), .bufferLengthMs = v[11].toInt(),
                           .replayGain = ReplayGainProcessor::outputInfo(t, {.mode = processing == Engine::NoProcessing ? Mode::Off : v[5] == "0" ? Mode::Track : Mode::Album, .processing = processing, .rgPreampDb = v[6].toDouble(), .nonRgPreampDb = v[7].toDouble()})};
    ScriptContext context; context.playback = &playback;
    QStringList out;
    for(const char* n : {"samplerate", "channels", "channel_mask", "bitdepth", "device", "dsps", "dsp_preset", "volume", "rg_source", "rg_mode", "rg_gain", "rg_peak", "rg_peak_db", "buffer_length"}) out << parser.evaluate(QString("[%output_%1%]").arg(n), about, context);
    return out.join('/');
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
    ScriptRegistry::instance().finalise();
    if(what == "problem" || what == "rule" || what == "layout" || what == "auto") {
        const TrackList library = what == "auto" ? tracks(argv[3]) : TrackList{};
        for(const QByteArray& rec : read(argv[2]).split('\x1e')) {
            const auto parts = QString::fromUtf8(rec).split(u'\x1f');
            QByteArray out;
            if(what == "problem" && parts.size() == 2) out = AutoPlaylistQueryBuilder::queryError(parts[0], parts[1]).toUtf8();
            else if(what == "layout") out = AutoPlaylistQueryBuilder::formatQuery(parts[0]).toUtf8();
            else if(what == "rule") {
                const auto rules = AutoPlaylistQueryBuilder::rules(parts[0], {});
                out = rules ? AutoPlaylistQueryBuilder::query(*rules).first.toUtf8() : QByteArray{"-"};
            }
            else if(parts.size() == 4) {
                TrackList before;
                for(const auto& n : parts[3].split(u' ', Qt::SkipEmptyParts)) before.push_back(library.at(n.toInt()));
                // Some incomplete searches throw, which would end the player.
                try { for(const auto& t : Playlist::calculateAutoPlaylistTracks(library, before, parts[0], parts[1], parts[2] == u"1", ScriptSearchOptions{})) out += QByteArray::number(t.id()) + ' '; } catch(const std::bad_variant_access&) { out = "throws"; }
            }
            out += '\x1e';
            std::fwrite(out.constData(), 1, out.size(), stdout);
        }
        return 0;
    }
    const TrackList all = tracks(argv[3]);
    ScriptParser parser{&registry};
    parser.setCacheLimit(1);
    ScriptSearchOptions how{};
    const QString fields = QString::fromLatin1(TrackQueryFilter::DefaultSearchScript);
    if(what == "search-starts") how = {fields, ScriptSearchMode::MatchWordBeginnings}; else if(what == "search-any") how = {fields, ScriptSearchMode::MatchAnywhere}; else if(what == "search-own") how = {QStringLiteral("%title% ($upper(%artist%))"), ScriptSearchMode::MatchWordBeginnings};
    TrackQueryFilter filter{how, &registry};
    for(const QByteArray& rec : read(argv[2]).split('\x1e')) {
        const QString s = QString::fromUtf8(rec);
        if(what == "output") { const QByteArray r = output(parser, s, all.front()).toUtf8(); std::fwrite(r.constData(), 1, r.size(), stdout); }
        else if(what == "eval") {
            const auto script = parser.parse(s);
            for(const auto& t : all) { const QByteArray r = parser.evaluate(script, t).toUtf8(); std::fwrite(r.constData(), 1, r.size(), stdout); std::putchar('\x1d'); }
        }
        else for(const auto& t : filter.filter(s, all)) std::printf("%d ", t.id());
        std::putchar('\x1e');
    }
}
