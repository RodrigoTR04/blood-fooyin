// gram RAW CHANNELS RATE SIZE OCTAVES MIN_DB MAX_DB WINDOW ROWS: the levels that the spectrogram shows for the first
// channel of interleaved 32-bit floats, from the highest frequency down, or -1 for those that are too weak.
// `gram.inc` is the code for them taken out of src/plugins/spectrogram/spectrogramutils.cpp:
//   sed -n '/^constexpr auto MinimumLog/p; /^double binPositionForRatio/,/^} \/\/ namespace$/p' FILE | sed '$d'
//   sed -n '/^void fillSpectrumSection/,/^}/p' FILE
#include <core/engine/dsp/realfft.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <span>
#include <utility>
#include <vector>
struct VisualisationSession {
    struct SpectrumWindow {
        int fftSize, sampleRate; std::vector<float> magnitudes;
        bool isValid() const { return true; }
        int binCount() const { return int(magnitudes.size()); }
        std::span<const float> bins() const { return magnitudes; }
    };
};
struct SpectrogramConfig { bool logFrequency; int minDb, maxDb; };
#include "gram.inc"
int main(int, char** argv)
{
    const int channels = std::atoi(argv[2]), rate = std::atoi(argv[3]), size = std::atoi(argv[4]), window = std::atoi(argv[8]), rows = std::atoi(argv[9]);
    std::vector<float> all(size_t(size) * channels), in(size), out(rows);
    std::FILE* f = std::fopen(argv[1], "rb");
    if(!f || std::fread(all.data(), 4, all.size(), f) != all.size()) return 1;
    float sum{0};
    for(int i = 0; i < size; ++i) {
        const float p = float(i) * 2.0F * std::numbers::pi_v<float> / float(size - 1);
        const float gain = window == 2 ? 1.0F : window == 1 ? 0.5F * (1.0F - std::cos(p)) : 0.35875F - (0.48829F * std::cos(p)) + (0.14128F * std::cos(2.0F * p)) - (0.01168F * std::cos(3.0F * p));
        sum += gain;
        in[i] = all[size_t(i) * channels] * gain;
    }
    VisualisationSession::SpectrumWindow w{size, rate, std::vector<float>(size / 2 + 1)};
    Fooyin::Dsp::RealFft fft{size};
    fft.transformMagnitudes(in, w.magnitudes);
    for(float& x : w.magnitudes) x *= float(size) / sum;
    fillSpectrumSection(out, 0, rows, w, {std::atoi(argv[5]) != 0, std::atoi(argv[6]), std::atoi(argv[7])});
    for(const float x : out) std::printf("%.6f\n", x);
}
