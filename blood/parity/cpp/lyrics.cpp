// Prints what the lyrics parser makes of each record (ending with 0x1e) in the given file, or with a second argument how
// alike the two names in each record are, which 0x1f separates.
#include <plugins/lyrics/lyrics.h>
#include <plugins/lyrics/lyricsparser.h>
#include <utils/stringutils.h>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
int main(int argc, char** argv)
{
    QFile f{QString::fromLocal8Bit(argv[1])};
    if(!f.open(QIODevice::ReadOnly)) return 2;
    for(const QByteArray& rec : f.readAll().split('\x1e')) {
        QByteArray out;
        if(argc > 2) {
            const auto names = rec.split('\x1f');
            if(names.size() == 2) out = QByteArray::number(Utils::similarityRatio(QString::fromUtf8(names[0]), QString::fromUtf8(names[1]), Qt::CaseInsensitive));
        }
        else {
            const auto l = Lyrics::parse(rec);
            const auto& m = l.metadata;
            const int kind = l.isValid() ? int(l.type) - 1 : 0;
            out += QByteArray::number(kind) + ' ' + QByteArray::number(qint64(l.offset));
            for(const auto& s : {m.title, m.artist, m.album, m.author, m.length, m.lrcAuthor, m.tool, m.version}) out += '|' + s.toUtf8();
            out += '\n';
            for(const auto& line : l.lines) {
                out += QByteArray::number(quint64(line.timestamp)) + '+' + QByteArray::number(quint64(line.duration));
                for(const auto& w : line.words) out += '\x1f' + QByteArray::number(quint64(w.timestamp)) + '+' + QByteArray::number(quint64(w.duration)) + ' ' + w.word.toUtf8();
                out += '\n';
            }
            for(const uint64_t at : {0, 1000, 5000, 61000, 90000}) { const auto r = l.lineRange(at); out += QByteArray::number(quint64(r.first)) + '-' + QByteArray::number(quint64(r.second)) + ' '; }
        }
        out += '\x1e';
        fwrite(out.constData(), 1, out.size(), stdout);
    }
}
