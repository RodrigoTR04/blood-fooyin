// Prints what's made of the CUE sheet in each record (ending with 0x1e) of the given file. Records are the letter P, F
// or E, for a sheet, one in a file, or one to change first. For P and F, what goes first as a digit and the sheet follow.
// For E it's the track, 0x1f, fields as NAME=value with 0x1d between values and 0x1c between fields, 0x1f, the sheet, and
// after 0x1f each the fields that belong to the album and those that may, with `;` between them. W makes a sheet from a file's
// name, 0x1f, its rate, 0x1f, whether to write fields, and tracks after 0x1f: start, title, artists, album, album artists,
// genres, date, disc and composers with 0x1c between them.
#include <core/playlist/cuedocument.h>
#include <core/playlist/parsers/cueparser.h>
#include <core/track.h>
#include "core/playlist/cuewriter.cpp"
#include <QBuffer>
#include <QDir>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
using namespace Qt::StringLiterals;
static Track file(const Track& t)
{
    Track out{t};
    out.setTitle(u"File title"_s); out.setAlbum(u"File album"_s); out.setAlbumArtists({u"File artist"_s}); out.setTrackNumber(u"7"_s);
    out.setDuration(600000); out.setModifiedTime(5000);
    out.addExtraTag(u"MOOD"_s, u"Calm"_s); out.addExtraTag(u"CUE_TRACK02_TITLE"_s, u"Special"_s); out.addExtraTag(u"CUE_TRACK1_MOOD"_s, u"Wild"_s);
    return out;
}
static QString gain(bool has, float x) { return has ? QString::number(x, 'f', 3) : u"-"_s; }
int main(int, char** argv)
{
    QFile f{QString::fromLocal8Bit(argv[1])};
    if(!f.open(QIODevice::ReadOnly)) return 2;
    for(const QByteArray& rec : f.readAll().split('\x1e')) {
        QByteArray out;
        if(!rec.isEmpty()) {
            const char kind = rec[0];
            QByteArray text = rec.mid(1);
            if(kind == 'W') {
                const auto parts = QString::fromUtf8(text).split(QChar{0x1f});
                TrackList tracks;
                std::vector<uint64_t> starts; std::vector<std::optional<uint64_t>> gaps;
                const auto list = [](const QString& s) { return s.isEmpty() ? QStringList{} : s.split(QChar{0x1d}); };
                for(qsizetype i{3}; i < parts.size(); ++i) {
                    const auto a = parts[i].split(QChar{0x1c});
                    Track t{u"/x.flac"_s};
                    starts.push_back(a[0].toULongLong());
                    t.setTitle(a[1]); t.setArtists(list(a[2])); t.setAlbum(a[3]); t.setAlbumArtists(list(a[4])); t.setGenres(list(a[5]));
                    t.setDate(a[6]); t.setDiscNumber(a[7]); t.setComposers(list(a[8]));
                    tracks.push_back(t); gaps.push_back(a.size() > 9 && !a[9].isEmpty() ? std::optional<uint64_t>{a[9].toULongLong()} : std::nullopt);
                }
                const auto made = CueWriter::generate(parts[0], tracks, starts, parts[1].toInt(), parts[2] == u"1", gaps);
                out += made ? *made : QByteArray{"refused"};
            }
            else if(kind == 'E') {
                const auto parts = text.split('\x1f');
                CueMetadata changes;
                for(const auto& c : parts[1].split('\x1c')) {
                    const int eq = c.indexOf('=');
                    QStringList values;
                    if(eq + 1 < c.size()) for(const auto& v : c.mid(eq + 1).split('\x1d')) values.append(QString::fromUtf8(v));
                    changes[QString::fromUtf8(c.left(eq))] = values;
                }
                auto d = CueDocument::parse(QString::fromUtf8(parts[2]));
                const bool ok = d.updateTrack(parts[0].toInt(), changes, CueMetadataScope{.globalFields = CueMetadataScope::normaliseFields(QString::fromUtf8(parts[3]).split(u';')), .inheritedFields = CueMetadataScope::normaliseFields(QString::fromUtf8(parts[4]).split(u';'))});
                out += ok ? d.text().toUtf8() : QByteArray{"refused"};
            }
            else {
                const auto priority = static_cast<CueMetadataPriority>(text[0] - '0');
                text = text.mid(1);
                QBuffer b{&text}; b.open(QIODevice::ReadOnly);
                PlaylistParser::ReadPlaylistEntry read; read.readTrack = file;
                CueParser p;
                const auto tracks = kind == 'F' ? p.readPlaylist(&b, u"/none/image.flac"_s, QDir{}, read, false, priority)
                                                : p.readPlaylist(&b, u"/none/a.cue"_s, QDir{u"/none"_s}, read, false, priority);
                for(const auto& t : tracks) {
                    const auto s = [](const QStringList& l) { return l.join(u'\x1d'); };
                    const auto props = t.extraProperties();
                    const auto prop = [&props](const char* n) { const auto* v = props.find(QString::fromLatin1(n)); return v ? *v : QString{}; };
                    QStringList extra;
                    const auto tags = t.extraTags();
                    for(const auto& [n, v] : tags) extra.append(n + u'=' + s(v));
                    extra.sort();
                    const QStringList all{t.filepath(), t.title(), s(t.artists()), t.album(), s(t.albumArtists()), s(t.genres()), s(t.composers()), s(t.performers()), t.comment(), t.date(),
                        t.trackNumber(), t.trackTotal(), t.discNumber(), t.discTotal(), extra.join(u';'), QString::number(t.offset()), QString::number(t.duration()),
                        prop("_CUE_INDEX01_SECTOR"), prop("_CUE_END_SECTOR").isEmpty() ? u"0"_s : prop("_CUE_END_SECTOR"), prop("_CUE_TRACK_NUMBER"), QString::number(prop("_CUE_SOURCE_KIND") == u"0"),
                        gain(t.hasTrackGain(), t.rgTrackGain()), gain(t.hasTrackPeak(), t.rgTrackPeak()), gain(t.hasAlbumGain(), t.rgAlbumGain()), gain(t.hasAlbumPeak(), t.rgAlbumPeak())};
                    out += all.join(u'|').toUtf8() + '\n';
                }
            }
        }
        out += '\x1e';
        fwrite(out.constData(), 1, out.size(), stdout);
    }
}
