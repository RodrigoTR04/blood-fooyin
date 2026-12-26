// write JOBS: changes tags. A job is `file=PATH`, then `NAME=VALUE` for each value, where an empty one removes the tag
// and RATING is from 0 to 1. There's an empty line between jobs.
// kinds FILE...: what format each is in, how it was made and which tags it has.
// read PATHS: what's in each file, one to a line of PATHS.
#include "core/engine/input/taglibparser.h"
#include <core/engine/audioinput.h>
#include <core/constants.h>
#include <core/track.h>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
static QString all(const char* path) { QFile f{QString::fromLocal8Bit(path)}; return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString{}; }
static void set(Track& t, const QString& n, const QStringList& v)
{
    const QString one = v.value(0);
    if(n == "TITLE") t.setTitle(one); else if(n == "ARTIST") t.setArtists(v); else if(n == "ALBUM") t.setAlbum(one); else if(n == "ALBUMARTIST") t.setAlbumArtists(v);
    else if(n == "GENRE") t.setGenres(v); else if(n == "COMPOSER") t.setComposers(v); else if(n == "PERFORMER") t.setPerformers(v); else if(n == "COMMENT") t.setComment(one);
    else if(n == "DATE") t.setDate(one); else if(n == "TRACKNUMBER") t.setTrackNumber(one); else if(n == "TRACKTOTAL") t.setTrackTotal(one);
    else if(n == "DISCNUMBER") t.setDiscNumber(one); else if(n == "DISCTOTAL") t.setDiscTotal(one); else if(n == "RATING") t.setRating(one.toFloat()); else if(n == "PLAYS") t.setPlayCount(one.toInt());
    else if(v.isEmpty()) t.removeExtraTag(n); else t.replaceExtraTag(n, v);
}
template <typename F> static bool with(const QString& path, QIODevice::OpenMode mode, F f)
{
    QFile file{path}; if(!file.open(mode)) return false;
    AudioSource source; source.filepath = path; source.device = &file;
    TagLibReader reader; Track track{path};
    return reader.init(source) && reader.readTrack(source, track) && f(reader, source, track);
}
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    if(QByteArray{argv[1]} == "opus") {
        // opus FILE MODE TRACK ALBUM: saves gains, which are in parts of 256 to the decibel or `-`, with a part of them in the header.
        return !with(QString::fromLocal8Bit(argv[2]), QIODevice::ReadWrite, [&](auto& reader, auto& source, Track& t) {
            const auto set = [](const char* x) { return QByteArray{x} == "-" ? float(Fooyin::Constants::InvalidGain) : std::atoi(x) / 256.0F + 5.0F; };
            t.setRGTrackGain(set(argv[4])); t.setRGAlbumGain(set(argv[5]));
            const auto mode = static_cast<OpusRGWriteMode>(std::atoi(argv[3]));
            Track ready = prepareOpusRGWriteTrack(t, mode);
            // As the window with the results does.
            if(mode == OpusRGWriteMode::LeaveNull && t.hasOpusHeaderGain()) ready.setOpusHeaderGainQ78(0);
            return reader.writeTrack(source, ready, AudioReader::Metadata);
        });
    }
    if(QByteArray{argv[1]} == "kinds") {
        // kinds FILE...: the format of each, how many bits it has and whether sound was lost.
        for(int i{2}; i < argc; ++i) {
            QString out = "none";
            with(QString::fromLocal8Bit(argv[i]), QIODevice::ReadOnly, [&](auto&, auto&, Track& t) {
                out = QStringList{t.codec(), QString::number(std::max(t.bitDepth(), 0)), t.encoding(), t.codecProfile(), t.tool(), t.tagType("+")}.join('|'); return true;
            });
            std::printf("%s\n", out.toUtf8().constData());
        }
        return 0;
    }
    if(QByteArray{argv[1]} == "write") {
        for(const QString& job : all(argv[2]).split("\n\n", Qt::SkipEmptyParts)) {
            QStringList lines = job.split('\n', Qt::SkipEmptyParts); const QString path = lines.takeFirst().mid(5);
            QMap<QString, QStringList> changes;
            for(const QString& l : lines) { const auto i = l.indexOf('='); auto& v = changes[l.left(i)]; if(i + 1 < l.size()) v << l.mid(i + 1); }
            const bool ok = with(path, QIODevice::ReadWrite, [&](auto& reader, auto& source, Track& t) {
                AudioReader::WriteOptions options = AudioReader::Metadata;
                for(const auto& [n, v] : changes.asKeyValueRange()) { set(t, n, v); if(n == "RATING") options |= AudioReader::Rating; if(n == "PLAYS") options |= AudioReader::Playcount; }
                return reader.writeTrack(source, t, options);
            });
            std::printf("%d\n", ok);
        }
        return 0;
    }
    for(const QString& path : all(argv[2]).split('\n', Qt::SkipEmptyParts)) {
        with(path, QIODevice::ReadOnly, [&](auto& reader, auto& source, Track& t) {
            QStringList l{"TITLE=" + t.title(), "ARTIST=" + t.artists().join('|'), "ALBUM=" + t.album(), "ALBUMARTIST=" + t.albumArtists().join('|'), "GENRE=" + t.genres().join('|'), "COMPOSER=" + t.composers().join('|'),
                          "PERFORMER=" + t.performers().join('|'), "COMMENT=" + t.comment(), "DATE=" + t.date(), "TRACK=" + t.trackNumber() + "/" + t.trackTotal(), "DISC=" + t.discNumber() + "/" + t.discTotal(),
                          QString("RATING=%1").arg(std::max(t.rating(), 0.0F)), QString("PLAYS=%1").arg(t.playCount())};
            const auto db = [](bool has, float x) { return has ? QString::number(x, 'f', 2) : QString{}; };
            l << "GAINS=" + db(t.hasTrackGain(), t.rgTrackGain()) + "|" + db(t.hasTrackPeak(), t.rgTrackPeak()) + "|" + db(t.hasAlbumGain(), t.rgAlbumGain()) + "|" + db(t.hasAlbumPeak(), t.rgAlbumPeak());
            for(const auto& [n, v] : t.extraTags()) l << "+" + n + "=" + v.join('|');
            const QByteArray cover = reader.readCover(source, t, Track::Cover::Front);
            l << "cover=" + QCryptographicHash::hash(cover, QCryptographicHash::Md5).toHex();
            std::printf("%s\x1d", l.join('\n').toUtf8().constData());
            return true;
        });
        std::printf("\x1e");
    }
}
