// convert LIST: does each line of LIST, IN|FORMAT|RATE|KBPS|QUALITY|LEVEL|BITS|GAIN|OUT, as fooyin's converter does, without
// writing tags. GAIN is `none`, `track` or `album`. Prints what went wrong for each, or `ok`.
#include <core/engine/conversion/conversionrunner.h>
#include <core/scripting/scriptregistry.h>
#include <core/engine/input/ffmpeg/ffmpegencoder.h>
#include <core/engine/input/ffmpeg/ffmpeginput.h>
#include <core/engine/input/taglibparser.h>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <cstdio>
using namespace Fooyin;
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    ScriptRegistry::instance().finalise();
    AudioLoader loader;
    loader.addDecoder(QStringLiteral("FFmpeg"), [] { return std::make_unique<FFmpegDecoder>(); });
    loader.addReader(QStringLiteral("TagLib"), [] { return std::make_unique<TagLibReader>(); });
    AudioEncoderRegistry registry;
    registry.addEncoderBackend(QStringLiteral("ffmpeg"), QStringLiteral("FFmpeg"), [] { return std::make_unique<FFmpegEncoder>(); });
    QFile list{QString::fromLocal8Bit(argv[1])};
    if(!list.open(QIODevice::ReadOnly)) return 1;
    const QStringList rates{"plain", "variable", "constrained", "quality", "average", "constant", "lossless"};
    for(const QString& line : QString::fromUtf8(list.readAll()).split('\n', Qt::SkipEmptyParts)) {
        const QStringList a = line.split('|');
        ConversionPreset preset;
        for(const auto& info : FFmpegEncoder{}.availableEncoders()) if(info.id == QStringLiteral("ffmpeg-") + a[1]) preset.encoder.profile = info.profile;
        preset.encoder.profile.mode = EncoderMode(rates.indexOf(a[2]));
        preset.encoder.profile.bitrateKbps = a[3].toInt();
        preset.encoder.profile.quality = a[4].toDouble();
        preset.encoder.profile.compressionLevel = a[5].toInt();
        const int bits = a[6].toInt();
        preset.encoder.outputSampleFormat = bits == 8 ? SampleFormat::U8 : bits == 16 ? SampleFormat::S16 : bits == 24 ? SampleFormat::S24In32 : bits == 32 ? SampleFormat::S32 : SampleFormat::Unknown;
        preset.destination.mode = DestinationMode::FixedFolder;
        const QFileInfo out{a[8]};
        preset.destination.fixedFolder = out.path();
        preset.destination.filenamePattern = out.completeBaseName();
        preset.destination.existingFileMode = ExistingFileMode::Overwrite;
        preset.processing.transferMetadata = preset.processing.transferRating = preset.processing.transferPictures = false;
        preset.processing.replayGainMode = a[7] == "track" ? ConversionReplayGainMode::Track : a[7] == "album" ? ConversionReplayGainMode::Album : ConversionReplayGainMode::None;
        Track track{a[0]};
        loader.readTrackMetadata(track);
        ConversionRunner::Request request;
        request.audioLoader = &loader;
        request.encoderRegistry = &registry;
        request.job.tracks = {track};
        request.job.preset = preset;
        const auto results = ConversionRunner::run(request);
        std::printf("%s\n", results.front().status == ConversionResultStatus::Succeeded ? "ok" : qPrintable(results.front().error));
    }
    return 0;
}
