// [peak:]FILE...: the gain and peak of each file by the C++ version's scanner that uses FFmpeg, and their gain together.
#include "../../../src/plugins/rgscanner/ffmpegscanner.cpp"
#include <QCoreApplication>
#include <cstdio>
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    av_log_set_level(AV_LOG_QUIET);
    const bool peak = QByteArray{argv[1]}.startsWith("peak:");
    FFmpegContext context{peak};
    const auto show = [](const ReplayGainResult& r) { std::printf("%.6f %.6f\n", r.gain, r.peak); };
    for(int i = 1; i < argc; ++i) {
        QString path = QString::fromLocal8Bit(argv[i]); if(peak) path = path.mid(5);
        const Fooyin::Track track{path};
        if(i == 1 && !setupTrack(context, track, context.albumFilter)) return 1;
        if(!setupTrack(context, track, context.trackFilter)) return 1;
        show(handleTrack(context, true));
    }
    finishFilter(context.albumFilter.filterContext);
    show(extractRGValues(context.albumFilter.filterGraph.get(), peak));
}
