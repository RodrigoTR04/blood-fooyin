// Runs the C++ version's logic for audio CDs on the lines of a file, for compare_cd.py. The first letter says what a line is.
#include "accuraterip.h"
#include "cddapregap.h"
#include "cddareader.h"
#include "cddasectorreader.h"
#include "cddatoc.h"
#include "cddadrivesettings.h"
#include <core/track.h>
#include <QFile>
#include <cstdio>
#include <map>
using namespace Fooyin; using namespace Fooyin::Cdda;
static CdToc toc(const QString& s) {
    const auto p = s.split(u' '); CdToc t; t.firstTrackNumber = p[0].toInt(); t.lastTrackNumber = p[1].toInt(); t.leadoutSector = p[2].toInt();
    for(const auto& x : p[3].split(u',', Qt::SkipEmptyParts)) { const auto q = x.split(u':'); t.tracks.push_back({q[0].toInt(), q[1].toInt(), q[2].toInt(), q[3] == u"1"}); }
    return t;
}
static int bcd(int n) { return n / 10 << 4 | n % 10; }
QByteArray block(const CdToc& t, const std::vector<int>& gaps, int sector, int attempt, int seed) {
    const long h = (sector * 7919L + attempt * 104729L + seed * 1299709L) % 101;
    int track{0}, index{1};
    for(size_t i{0}; i < t.tracks.size(); ++i) if(sector >= t.tracks[i].firstSector - gaps[i]) { track = t.tracks[i].number; index = sector < t.tracks[i].firstSector ? 0 : 1; }
    unsigned char b[16]{}; const int at = sector + 150;
    b[0] = seed % 3 == 1 && h % 9 == 4 ? 2 : 1; b[1] = bcd(track); b[2] = bcd(index); b[7] = bcd(at / 75 / 60); b[8] = bcd(at / 75 % 60); b[9] = bcd(at % 75);
    unsigned crc{0}; for(int i{0}; i < 10; ++i) { crc ^= b[i] << 8; for(int k{0}; k < 8; ++k) crc = (crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1) & 0xffff; }
    crc ^= 0xffff; b[10] = crc >> 8; b[11] = crc & 255;
    if(seed % 5 == 2 && h < 12) b[9] ^= 1;
    return {reinterpret_cast<char*>(b), 16};
}
struct Fake : CdDriveSession {
    CdToc t; std::vector<int> gaps; int seed{0}; std::map<int, int> tries;
    std::expected<CdToc, CdError> readToc() override { return t; }
    std::expected<QByteArray, CdError> readSubchannelQ(int s) override { return block(t, gaps, s, tries[s]++, seed); }
    std::expected<CdSectorRead, CdError> readAudioSectors(int first, int count) override {
        QByteArray b; for(int i{0}; i < count * 588; ++i) { const uint32_t n = first * 588 + i + 1; b.append(reinterpret_cast<const char*>(&n), 4); } return CdSectorRead{b, count};
    }
    std::expected<CdSectorRead, CdError> readAudioSectorsSecure(int f, int c, CdRippingSecurity) override { return readAudioSectors(f, c); }
    void cancel() override { }
};
int main(int, char** a) {
    QFile f{QString::fromLocal8Bit(a[1])}; f.open(QIODevice::ReadOnly);
    for(const QString& line : QString::fromUtf8(f.readAll()).split(u'\x1e', Qt::SkipEmptyParts)) {
        const QString s = line.mid(1); const auto p = s.split(u'|'); QString out;
        switch(line.at(0).unicode()) {
            case 'T': { const auto t = toc(s); const auto i = musicBrainzDiscId(t); const auto r = accurateRipDiscId(t);
                out = (i ? *i : QString{}) + u'|' + musicBrainzToc(t).value_or(QString{}) + u'|' + (r ? accurateRipDiscUrl(*r).toString() : QString{}); break; }
            case 'Q': { const auto r = parseSubchannelQ(QByteArray::fromHex(p[0].toLatin1()), p[1].toInt());
                out = !r ? u"wrong"_qs : !*r ? u"other"_qs : u"%1 %2 %3"_qs.arg((*r)->track).arg((*r)->index).arg((*r)->sector); break; }
            case 'G': { Fake k; k.t = toc(p[0]); k.seed = p[3].toInt(); for(const auto& x : p[1].split(u',')) k.gaps.push_back(x.toInt());
                const auto r = discoverPregap(k, k.t, p[2].toInt(), {}); int reads{0}; for(const auto& [x, n] : k.tries) reads += n;
                out = (!r ? u"unknown"_qs : !*r ? u"none"_qs : QString::number(**r)) + u" %1"_qs.arg(reads); break; }
            case 'W': { Fake k; k.t = toc(p[0]); CddaSectorReader r{&k, CdRippingSecurity::Disabled}; const int n = p[1].toInt() - k.t.firstTrackNumber;
                const auto got = r.readCorrectedFrames(k.t, k.t.tracks[n], p[2].toULongLong(), p[3].toInt(), p[4].toInt());
                if(!got) { out = u"wrong"_qs; break; }
                const auto* d = reinterpret_cast<const uint32_t*>(got->pcm.constData()); int c = got->framesRead, before{0}, after{0}; while(before < c && !d[before]) ++before; while(after < c - before && !d[c - 1 - after]) ++after;
                bool good{true}; for(int i{before + 1}; i < c - after; ++i) good &= d[i] == d[i - 1] + 1;
                out = u"%1 %2 %3 %4%5"_qs.arg(before).arg(after).arg(before < c ? d[before] - 1 : 0).arg(c - before - after).arg(good ? QString{} : u" gaps"_qs); break; }
            case 'D': { const auto all = parseAccurateRipDriveOffsets(p[0].toUtf8()); const auto show = [](const auto& d) { return u"%1/%2/%3/%4/%5"_qs.arg(d.name).arg(d.correctionSampleFrames).arg(d.submissions).arg(d.agreementPercent).arg(d.purged ? 1 : 0); };
                for(const auto& d : all) out += show(d) + u';'; const auto one = findAccurateRipDriveOffset(all, p[1], p[2]); out += one ? show(*one) : u"-"_qs; break; }
            case 'L': { const auto t = toc(p[0]); CdText x; const auto words = [](const QString& w) { const auto q = w.split(u'~'); return CdTextFields{q[0], q[1], q[2], q[3], q[4], q[5]}; };
                x.disc = words(p[1]); for(int i{2}; i < p.size(); ++i) { const auto w = words(p[i]); if(!w.empty()) x.tracks.emplace(i - 1, w); }
                const auto id = musicBrainzDiscId(t); const auto r = tracksForDisc(t, id.value_or(QString{}), x); if(!r) break;
                for(const auto& k : *r) out += QStringList{k.filepath(), k.title(), k.album(), k.artists().join(u'/'), k.albumArtists().join(u'/'), k.genres().join(u'/'), k.composers().join(u'/'), k.comment(), k.trackNumber(), k.trackTotal(), QString::number(k.duration()), QString::number(k.bitrate()), k.codec(), k.extraTag(u"ISRC"_qs).join(u'/')}.join(u'\x1f') + u';';
                break; }
        }
        std::fputs(out.toUtf8().constData(), stdout); std::fputc('\n', stdout);
    }
}
