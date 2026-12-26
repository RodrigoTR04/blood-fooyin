// rip ANSWER RAW...: what AccurateRip's numbers are for a CD whose tracks are files of 16-bit stereo samples: its address,
// both sums of each track, the offset that fits ANSWER best, and the sums and how many others confirm them at that.
#include <core/engine/verification/accuraterip.h>
#include <core/engine/audiobuffer.h>
#include <QCoreApplication>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
static QByteArray read(const char* path) { QFile f{QString::fromLocal8Bit(path)}; return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{}; }
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    const AudioFormat format{SampleFormat::S16, 44100, 2};
    TrackList tracks; std::vector<QByteArray> sound;
    for(int i = 2; i < argc; ++i) { Track t{QStringLiteral("/%1.flac").arg(i)}; t.setTrackNumber(QString::number(i - 1)); tracks.push_back(t); sound.push_back(read(argv[i])); }
    const auto feed = [&](auto& v) {
        for(size_t i = 0; i < tracks.size(); ++i) {
            v.trackStarted(tracks[i], format);
            for(qsizetype at = 0; at < sound[i].size(); at += 40000) { const auto part = sound[i].mid(at, 40000); v.sourceAudio(tracks[i], AudioBuffer{reinterpret_cast<const uint8_t*>(part.constData()), size_t(part.size()), format, 0}); }
            v.trackFinished(tracks[i], true);
        }
    };
    AccurateRip::AlbumVerifier album{tracks}; feed(album);
    const auto layout = album.layout();
    if(!layout) { std::printf("no disc\n"); return 0; }
    const auto id = AccurateRip::discId(*layout);
    if(!id) { std::printf("no disc\n"); return 0; }
    std::printf("%s\n", AccurateRip::discUrl(*id).toString().toUtf8().constData());
    const auto sums = [](const auto& all) { bool first = true; for(const auto& r : all) { std::printf("%s%u %u", first ? "" : " ", r.crcV1, r.crcV2); first = false; } std::printf("\n"); };
    sums(album.results({}));
    const auto pressings = AccurateRip::parseResponse(read(argv[1]), *id);
    if(!pressings) { std::printf("no answer\n"); return 0; }
    const auto offset = album.bestOffset(*pressings).sampleOffset;
    AccurateRip::OffsetVerifier again{*layout, *pressings, tracks, offset}; feed(again);
    std::printf("%d\n", offset); sums(again.results());
    bool first = true; for(const auto& r : again.results()) { std::printf("%s%d", first ? "" : " ", r.confidence); first = false; } std::printf("\n");
}
