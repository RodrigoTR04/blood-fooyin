// spectrum RAW CHANNELS RATE MS [NOTES SMOOTH BANDS LOW_HZ HIGH_HZ LOW_NOTE HIGH_NOTE PITCH TRANSPOSE MIN_DB MAX_DB WINDOW]: the bars that the spectrum shows for interleaved 32-bit floats.
// `parts.inc` is the code for bars taken out of src/plugins/spectrum/spectrumview.cpp:
//   sed -n '/^float magnitudeToScale/,/^QFont fontFromString/p' FILE | sed '$d'
//   sed -n '/^bool SpectrumView::updateLevelsFromSpectrum/,/^void SpectrumView::paint/p' FILE | sed '$d'
//   sed -n '/^void SpectrumView::invalidateBandMap/,/^void SpectrumView::ensureStaticLayer/p' FILE | sed '$d'
#include <core/engine/dsp/realfft.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <span>
#include <utility>
#include <vector>
constexpr auto A4NoteIndex = 57;
enum class LabelMode { Frequency, Notes };
struct VisualisationSession {
    struct SpectrumWindow {
        int fftSize, sampleRate; std::vector<float> magnitudes;
        bool isValid() const { return true; }
        std::span<const float> bins() const { return magnitudes; }
    };
};
struct SpectrumView {
    struct { int minFrequencyHz{50}, maxFrequencyHz{25000}, minNote{0}, maxNote{125}, pitchHz{440}, transpose{0}, amplitudeMinDb{-60}, amplitudeMaxDb{0}, amplitudeHoldTimeMs{0}, peakHoldTimeMs{500}; bool amplitudesEnabled{false}, peaksEnabled{true}, interpolate{true}; LabelMode labelMode{LabelMode::Frequency}; } m_config;
    struct BandBinRange { size_t startBin{1}, endBin{1}; bool available{false}; };
    std::vector<float> m_levels = std::vector<float>(80), m_peakLevels = std::vector<float>(80);
    std::vector<double> m_barHoldRemainingMs = std::vector<double>(80), m_peakHoldRemainingMs = std::vector<double>(80), m_bandCenterBins;
    std::vector<BandBinRange> m_bandBinRanges; std::vector<size_t> m_bandKeys; std::vector<int> m_lowResIndices;
    int m_bandMapFftSize{0}, m_bandMapSampleRate{0}, m_bandMapBandCount{0}, m_bandMapMinFrequencyHz{0}, m_bandMapMaxFrequencyHz{0}, m_lowResEnd{-1};
    // Only the bands of frequencies use them.
    float effectiveMinFrequencyHz() const { return float(m_config.minFrequencyHz); }
    float effectiveMaxFrequencyHz() const { return float(m_config.maxFrequencyHz); }
    bool updateLevelsFromSpectrum(const VisualisationSession::SpectrumWindow& spectrum);
    void invalidateBandMap();
    void ensureBandMap(const VisualisationSession::SpectrumWindow& spectrum);
};
#include "parts.inc"
int main(int argc, char** argv)
{
    SpectrumView v;
    int window = 0;
    if(argc > 5) {
        const auto at = [argv](int i) { return std::atoi(argv[5 + i]); };
        auto& c = v.m_config;
        c.labelMode = at(0) ? LabelMode::Notes : LabelMode::Frequency; c.interpolate = at(1);
        c.minFrequencyHz = at(3); c.maxFrequencyHz = at(4); c.minNote = at(5); c.maxNote = at(6); c.pitchHz = at(7); c.transpose = at(8);
        c.amplitudeMinDb = at(9); c.amplitudeMaxDb = at(10); window = at(11);
        const size_t count = at(0) ? size_t(c.maxNote - c.minNote + 1) : size_t(at(2));
        v.m_levels.assign(count, 0); v.m_peakLevels.assign(count, 0); v.m_barHoldRemainingMs.assign(count, 0); v.m_peakHoldRemainingMs.assign(count, 0);
    }
    const int channels = std::atoi(argv[2]), rate = std::atoi(argv[3]);
    const int size = Fooyin::Dsp::RealFft::nearestValidSize(int(std::atoll(argv[4]) * rate / 1000));
    std::vector<float> all(size_t(size) * channels), in(size), part(size / 2 + 1), gains(size);
    std::FILE* f = std::fopen(argv[1], "rb");
    if(!f || std::fread(all.data(), 4, all.size(), f) != all.size()) return 1;
    float sum{0};
    for(int i = 0; i < size; ++i) {
        const float p = float(i) * 2.0F * std::numbers::pi_v<float> / float(size - 1);
        sum += gains[i] = window == 2 ? 1.0F : window == 1 ? 0.5F * (1.0F - std::cos(p)) : 0.35875F - (0.48829F * std::cos(p)) + (0.14128F * std::cos(2.0F * p)) - (0.01168F * std::cos(3.0F * p));
    }
    Fooyin::Dsp::RealFft fft{size};
    VisualisationSession::SpectrumWindow w{size, rate, std::vector<float>(size / 2 + 1)};
    for(int c = 0; c < channels; ++c) {
        for(int i = 0; i < size; ++i) in[i] = all[size_t(i) * channels + c] * gains[i];
        fft.transformMagnitudes(in, part);
        for(size_t k = 0; k < part.size(); ++k) w.magnitudes[k] = std::max(w.magnitudes[k], part[k] * (float(size) / sum));
    }
    v.updateLevelsFromSpectrum(w);
    std::printf("%d\n", size);
    for(const float x : v.m_levels) std::printf("%.6f\n", x);
}
