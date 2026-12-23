// factor FILE: what samples are multiplied by, for each line of `track gain|peak|album gain|peak|mode|type|with|without|`.
// measure FILE...: the gain and peak of raw files of 64-bit floats, called `NAME.RATE.CHANNELS`, and their gain together.
#include "core/engine/output/postprocessor/replaygainprocessor.h"
#include <core/track.h>
#include <QCoreApplication>
#include <QFile>
#include <cmath>
#include <cstdio>
#include <ebur128.h>
using namespace Fooyin;
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    if(QByteArray{argv[1]} == "factor") {
        QFile f{argv[2]}; f.open(QIODevice::ReadOnly);
        for(const QString& line : QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts)) {
            const QStringList v = line.split('|');
            Track t{"a.mp3"};
            if(!v[0].isEmpty()) t.setRGTrackGain(v[0].toFloat());
            if(!v[1].isEmpty()) t.setRGTrackPeak(v[1].toFloat());
            if(!v[2].isEmpty()) t.setRGAlbumGain(v[2].toFloat());
            if(!v[3].isEmpty()) t.setRGAlbumPeak(v[3].toFloat());
            const auto processing = static_cast<Engine::RGProcessing>(v[4].toInt());
            const ReplayGainProcessor::RuntimeSettings s{.mode = processing == Engine::NoProcessing ? ReplayGainProcessor::SelectionMode::Off : v[5] == "0" ? ReplayGainProcessor::SelectionMode::Track : ReplayGainProcessor::SelectionMode::Album,
                                                          .processing = processing, .rgPreampDb = v[6].toDouble(), .nonRgPreampDb = v[7].toDouble()};
            std::printf("%.5f\n", std::pow(10.0, ReplayGainProcessor::outputInfo(t, s).gainDb / 20.0));
        }
        return 0;
    }
    // The same calls as in the scanner plugin.
    std::vector<ebur128_state*> states;
    const auto show = [](int result, double loudness) { result == EBUR128_SUCCESS && std::isfinite(loudness) ? std::printf("%.6f", -18 - loudness) : std::printf("none"); };
    for(int i = 2; i < argc; ++i) {
        const QStringList name = QString{argv[i]}.split('.');
        const auto channels = name.last().toUInt(); const auto rate = name[name.size() - 2].toULong();
        QFile f{argv[i]}; f.open(QIODevice::ReadOnly); const QByteArray data = f.readAll();
        auto* s = ebur128_init(channels, rate, EBUR128_MODE_I | EBUR128_MODE_SAMPLE_PEAK);
        ebur128_add_frames_double(s, reinterpret_cast<const double*>(data.constData()), size_t(data.size()) / 8 / channels);
        double x{0}, peak{0};
        const int r = ebur128_loudness_global(s, &x); show(r, x);
        for(unsigned c = 0; c < channels; ++c) { double p{0}; ebur128_sample_peak(s, c, &p); peak = std::max(peak, p); }
        std::printf(" %.6f\n", peak);
        states.push_back(s);
    }
    double x{0};
    const int r = ebur128_loudness_global_multiple(states.data(), states.size(), &x); show(r, x); std::printf("\n");
}
