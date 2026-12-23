// wave RAW CHANNELS TOTAL PIECES WIDTH [AVERAGE [FULL]]: measures interleaved 32-bit floats as the waveform seek bar does and fits that to WIDTH.
// Prints the highest, lowest and mean of every piece as the bits of floats, before and after.
#include <core/engine/audiobuffer.h>
#include <plugins/wavebar/waveformaccumulator.h>
#include <plugins/wavebar/waveformrescaler.h>
#include <QCoreApplication>
#include <QFile>
#include <bit>
#include <cstdio>
using namespace Fooyin;
using namespace Fooyin::WaveBar;
static void show(const WaveformData<float>& d)
{
    for(const auto& c : d.channelData) for(const auto* v : {&c.max, &c.min, &c.rms}) { for(const float x : *v) std::printf("%u ", std::bit_cast<uint32_t>(x)); std::printf("\n"); }
}
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    QFile f{QString::fromLocal8Bit(argv[1])};
    if(!f.open(QIODevice::ReadOnly)) return 1;
    const QByteArray raw = f.readAll();
    WaveformData<float> d;
    d.channels = std::atoi(argv[2]); d.channelData.resize(d.channels);
    d.format = AudioFormat{SampleFormat::F32, 44100, d.channels};
    WaveformAccumulator a{&d, std::strtoull(argv[3], nullptr, 10), std::atoi(argv[4])};
    for(qsizetype at = 0, step = 4096 * 4 * d.channels; at < raw.size(); at += step) {
        const auto part = raw.mid(at, step);
        a.process(AudioBuffer{reinterpret_cast<const uint8_t*>(part.constData()), size_t(part.size()), d.format, 0}, {});
    }
    a.finish(); d.complete = true;
    show(d);
    WaveformRescaler r;
    QObject::connect(&r, &WaveformRescaler::waveformRescaled, &r, [](const auto& out, auto) { show(out); }, Qt::DirectConnection);
    if(argc > 6) r.m_peakDisplayMode = static_cast<PeakDisplayMode>(std::atoi(argv[6]));
    if(argc > 7) r.m_normaliseToPeak = argv[7][0] == '1';
    r.rescale(d, std::atoi(argv[5]));
    return 0;
}
