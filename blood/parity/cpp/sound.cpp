// What the C++ version does to samples (32-bit floats in FILE, the result goes to standard output):
//   fade FILE RATE CHANNELS STEP...   its fader for pausing, stopping and between tracks. A STEP is in:MS:CURVE,
//                                     out:MS:CURVE or go:FRAMES.
//   stream FILE RATE CHANNELS STEP... the one for tracks that overlap, a frame at a time
//   pack BITS FILE                    samples as an output gets them: 16, 24 or 32
//   chain FILE RATE CHANNELS NEW ORDER BAND...  effects in that order: q silence, s swap, m mono, r sample rate,
//                                     e equaliser
//   stereo FILE RATE CHANNELS         mixed down to two
//   soxr FILE RATE CHANNELS NEW QUALITY BAND PHASE IMAGES  the SoX plugin, with a BAND in percent
#include <core/engine/audioconverter.h>
#include <core/engine/dsp/dspchain.h>
#include <core/engine/dsp/dspregistry.h>
#include "core/engine/dsp/downmixtostereodsp.h"
#include <core/engine/dsp/resamplerdsp.h>
#include <core/engine/dsp/skipsilencedsp.h>
#include <core/engine/output/outputfader.h>
#include <core/engine/pipeline/audiostream.h>
#include <plugins/equaliser/equaliserdsp.h>
#include <plugins/soxresampler/soxresamplerdsp.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace Fooyin;

static std::vector<float> samplesOf(const char* path)
{
    std::vector<float> all; float x{0};
    FILE* f = std::fopen(path, "rb"); while(std::fread(&x, 4, 1, f) == 1) all.push_back(x);
    return all;
}
static void write(double x) { const float y = float(x); std::fwrite(&y, 4, 1, stdout); }

static void through(DspNode* node, DspChain* chain, const std::vector<float>& in, int rate, int channels)
{
    const AudioFormat format{SampleFormat::F64, rate, channels};
    if(node) node->prepare(format); else chain->prepare(format);
    const auto put = [](const ProcessingBufferList& list) { for(size_t i = 0; i < list.count(); ++i) for(double x : list.item(i)->constData()) write(x); };
    uint64_t at{0};
    for(size_t i = 0; i < in.size(); i += 1024 * channels) {
        const std::vector<double> some(in.begin() + i, in.begin() + std::min(i + 1024 * channels, in.size()));
        ProcessingBufferList list; list.addChunk(ProcessingBuffer{some, format, at});
        at += some.size() / channels * 1000000000ULL / rate;
        if(node) node->process(list); else chain->process(list);
        put(list);
    }
    ProcessingBufferList list;
    if(node) node->flush(list, DspNode::FlushMode::EndOfTrack); else chain->flush(list, DspNode::FlushMode::EndOfTrack);
    put(list);
}

int main(int argc, char** argv)
{
    const std::string what = argv[1];
    if(what == "pack") {
        const auto in = samplesOf(argv[3]);
        const AudioFormat from{SampleFormat::F32, 48000, 1}, to{std::atoi(argv[2]) == 16 ? SampleFormat::S16 : std::atoi(argv[2]) == 24 ? SampleFormat::S24In32 : SampleFormat::S32, 48000, 1};
        std::vector<std::byte> out(in.size() * to.bytesPerSample());
        Audio::convert(from, reinterpret_cast<const std::byte*>(in.data()), to, out.data(), int(in.size()));
        std::fwrite(out.data(), 1, out.size(), stdout);
        return 0;
    }
    const auto in = samplesOf(argv[2]);
    const int rate = std::atoi(argv[3]), channels = std::atoi(argv[4]);
    const AudioFormat format{SampleFormat::F64, rate, channels};
    if(what == "fade" || what == "stream") {
        OutputFader fader; AudioStream stream{1, format, 4096};
        stream.applyCommand(AudioStream::Command::Play);
        size_t at{0};
        for(int i = 5; i < argc; ++i) {
            int n{0}, curve{0}; const bool go = std::sscanf(argv[i], "go:%d", &n) == 1, up = argv[i][0] == 'i';
            if(!go) {
                std::sscanf(std::strchr(argv[i], ':'), ":%d:%d", &n, &curve);
                if(what == "stream") {
                    stream.setFadeCurve(Engine::FadeCurve(curve));
                    if(up) stream.applyCommand(AudioStream::Command::Stop);
                    stream.applyCommand(up ? AudioStream::Command::StartFadeIn : AudioStream::Command::StartFadeOut, n);
                } else {
                    fader.setFadeCurve(Engine::FadeCurve(curve));
                    if(up) fader.fadeIn(n, 1.0, rate, 1); else fader.fadeOut(n, 1.0, rate, 1);
                }
                continue;
            }
            const size_t end = std::min(at + size_t(n) * channels, in.size());
            if(what == "stream") {
                for(; at < end; at += channels) { const double g = stream.calculateFadeGainRamp(1, rate).startGain; for(int c = 0; c < channels; ++c) write(in[at + c] * g); }
            } else {
                const std::vector<double> some(in.begin() + at, in.begin() + end);
                ProcessingBuffer buffer{some, format, 0};
                fader.processBuffer(buffer);
                for(double x : buffer.constData()) write(x);
                at = end;
            }
        }
        return 0;
    }
    if(what == "stereo") {
        DownmixToStereoDsp dsp;
        through(&dsp, nullptr, samplesOf(argv[2]), std::atoi(argv[3]), std::atoi(argv[4]));
        return 0;
    }
    if(what == "soxr") {
        SoxResamplerDSP dsp;
        dsp.setTargetSampleRate(std::atoi(argv[5])); dsp.setQuality(SoxResamplerDSP::Quality(std::atoi(argv[6])));
        dsp.setPassbandPercent(std::atof(argv[7])); dsp.setPhaseResponse(SoxResamplerDSP::PhaseResponse(std::atoi(argv[8])));
        dsp.setFullBandwidthUpsampling(std::atoi(argv[9]));
        through(&dsp, nullptr, in, rate, channels);
        return 0;
    }
    DspRegistry registry; DspChain chain;
    for(const char c : std::string{argv[6]}) {
        if(c == 'q') { auto d = registry.create(QStringLiteral("fooyin.dsp.skipsilence")); auto* s = static_cast<SkipSilenceDsp*>(d.get());
            s->m_minSilenceDurationMs = 500; chain.addNode(std::move(d)); }
        if(c == 's') chain.addNode(registry.create(QStringLiteral("fooyin.dsp.reversestereo")));
        if(c == 'm') chain.addNode(registry.create(QStringLiteral("fooyin.dsp.downmixtomono")));
        if(c == 'r') { auto d = std::make_unique<ResamplerDsp>(); d->setTargetSampleRate(std::atoi(argv[5])); d->setSoxrPrecision(28); chain.addNode(std::move(d)); }
        if(c == 'e') { auto d = std::make_unique<Equaliser::EqualiserDsp>(); d->setPreampDb(std::atof(argv[7])); for(int i = 8; i < argc; ++i) d->setBandDb(i - 8, std::atof(argv[i])); chain.addNode(std::move(d)); }
    }
    through(nullptr, &chain, in, rate, channels);
}
