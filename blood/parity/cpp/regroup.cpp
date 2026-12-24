// key SCRIPTS TRACKS: whether each script can tell which statistics a track has, and which each track gets with it.
// combine LINES: what tracks have together. Lines have what to do with plays, ratings and loves, and whether the first and
// last time are forgotten, and then five numbers for each track.
#define main eval_main
#include "eval.cpp"
#undef main
#include "core/library/statisticsutils.h"

int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    const QString what = argv[1];
    ScriptRegistry::instance().finalise();
    if(what == "combine") {
        for(const QByteArray& line : read(argv[2]).split('\n')) {
            const auto n = line.split(' ');
            if(n.size() < 5) continue;
            PlaybackStatisticsConfig config;
            config.playcount        = static_cast<PlaycountMergePolicy>(n[0].toInt());
            config.rating           = static_cast<RatingMergePolicy>(n[1].toInt());
            config.loved            = static_cast<LovedMergePolicy>(n[2].toInt());
            config.clearFirstPlayed = n[3] == "1";
            config.clearLastPlayed  = n[4] == "1";
            TrackList all;
            for(int i = 5; i + 4 < n.size(); i += 5) {
                Track t;
                t.setFirstPlayed(n[i].toULongLong()); t.setLastPlayed(n[i + 1].toULongLong()); t.setPlayCount(n[i + 2].toInt());
                if(n[i + 3] != "0") t.setRating(n[i + 3].toInt() / 10.0F);
                t.setLoved(n[i + 4] == "1");
                all.push_back(t);
            }
            const Track t = PlaybackStatistics::combineStatistics(all, config);
            std::printf("%llu %llu %d %d %d\n", (unsigned long long)t.firstPlayed(), (unsigned long long)t.lastPlayed(), t.playCount(), qRound(std::max(t.rating(), 0.0F) * 10), t.isLoved());
        }
        return 0;
    }
    TrackList all = tracks(argv[3]);
    for(auto& t : all) t.generateHash();
    for(const QByteArray& rec : read(argv[2]).split('\x1e')) {
        PlaybackStatisticsConfig config;
        config.script = QString::fromUtf8(rec);
        std::printf("%d", PlaybackStatistics::validateScript(config.script).isEmpty());
        for(const auto& t : all) {
            bool fallback{false};
            const QString key = PlaybackStatistics::evaluateKey(config, t, &fallback);
            std::printf(" %s%d", key.toUtf8().constData(), fallback);
        }
        std::printf("\n");
    }
}
