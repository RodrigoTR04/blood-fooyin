// Prints what's made of the CUE sheet in each record (ending with 0x1e) of the given file. Records are the letter P, F
// or E, for a sheet, one in a file, or one to change first, and the sheet. For E, what to change is before it: the track,
// 0x1f, fields as NAME=value with 0x1d between values and 0x1c between fields, and 0x1f.
#include <core/playlist/cuedocument.h>
#include <core/playlist/parsers/cueparser.h>
#include <core/track.h>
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
            if(kind == 'E') {
                const auto parts = text.split('\x1f');
                CueMetadata changes;
                for(const auto& c : parts[1].split('\x1c')) {
                    const int eq = c.indexOf('=');
                    QStringList values;
                    if(eq + 1 < c.size()) for(const auto& v : c.mid(eq + 1).split('\x1d')) values.append(QString::fromUtf8(v));
                    changes[QString::fromUtf8(c.left(eq))] = values;
                }
                auto d = CueDocument::parse(QString::fromUtf8(parts[2]));
                const bool ok = d.updateTrack(parts[0].toInt(), changes);
                out += ok ? d.text().toUtf8() : QByteArray{"refused"};
            }
            else {
                QBuffer b{&text}; b.open(QIODevice::ReadOnly);
                PlaylistParser::ReadPlaylistEntry read; read.readTrack = file;
                CueParser p;
                const auto tracks = kind == 'F' ? p.readPlaylist(&b, u"/none/image.flac"_s, QDir{}, read, false, CueMetadataPriority::Automatic)
                                                : p.readPlaylist(&b, u"/none/a.cue"_s, QDir{u"/none"_s}, read, false, CueMetadataPriority::Automatic);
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
