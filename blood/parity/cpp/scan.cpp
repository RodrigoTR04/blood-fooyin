// Prints "kind:utf8text" tokens for each NUL-free record (records end with 0x1e) in the given file.
#include <core/scripting/scriptscanner.h>
#include <QFile>
#include <cstdio>
#include <cstdlib>
using S = Fooyin::ScriptScanner;
int main(int argc, char** argv)
{
    if(argc < 3) return 2;
    QFile f{QString::fromLocal8Bit(argv[1])};
    if(!f.open(QIODevice::ReadOnly)) return 2;
    const auto mode = static_cast<S::WhitespaceMode>(std::atoi(argv[2]));
    for(const QByteArray& rec : f.readAll().split('\x1e')) {
        S s; s.setWhitespaceMode(mode); s.setup(QString::fromUtf8(rec));
        for(auto t = s.next(); t.type != S::TokEos; t = s.next())
            std::printf("%d:%s\x1f", int(t.type), t.value.toUtf8().constData());
        std::printf("\x1e");
    }
}
