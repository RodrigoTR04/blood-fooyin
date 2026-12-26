// FILE RATE CHANNELS PREAMP BAND...: samples (32-bit floats) through the C++ version's equaliser, 1024 frames at a time.
#include <plugins/equaliser/supereqadapter.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int argc, char** argv)
{
    std::vector<float> samples; float x{0};
    FILE* f = std::fopen(argv[1], "rb"); while(std::fread(&x, 4, 1, f) == 1) samples.push_back(x);
    const int rate = std::atoi(argv[2]), channels = std::atoi(argv[3]);
    Fooyin::Equaliser::SuperEq::Processor p{Fooyin::Equaliser::SuperEq::Processor::DefaultWindowBits};
    p.prepare(channels, rate);
    std::array<double, 18> bands{};
    for(int i = 5; i < argc && i < 23; ++i) bands[i - 5] = std::atof(argv[i]);
    p.setGainDb(std::atof(argv[4]), bands);
    std::vector<double> out;
    const auto write = [&](int frames) { for(int i = 0; i < frames * channels; ++i) { const float y = float(out[i]); std::fwrite(&y, 4, 1, stdout); } };
    for(size_t at = 0; at < samples.size(); at += 1024 * channels) {
        const std::vector<double> in(samples.begin() + at, samples.begin() + std::min(at + 1024 * channels, samples.size()));
        write(p.processInterleaved(in, out));
    }
    for(int n; (n = p.flushInterleaved(out)) > 0;) write(n);
}
