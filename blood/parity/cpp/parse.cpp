// Prints the expression tree and errors for each record (ending with 0x1e) in the given file.
#include <core/scripting/scriptparser.h>
#include <core/scripting/scriptregistry.h>
#include <QCoreApplication>
#include <QFile>
#include <cstdio>
using namespace Fooyin;
static void dump(const Expression& e, QByteArray& out)
{
    out += QByteArray::number(int(e.type)) + '\x1f';
    const auto list = [&](const ExpressionList& args) { for(const auto& a : args) { out += "("; dump(a, out); out += ")"; } };
    if(const auto* s = std::get_if<QString>(&e.value)) out += s->toUtf8();
    else if(const auto* f = std::get_if<FuncValue>(&e.value)) { out += f->name.toUtf8(); list(f->args); }
    else if(const auto* d = std::get_if<DateValue>(&e.value)) { list(d->args); out += '\x1d' + d->operand.toUtf8() + '\x1d' + d->endOperand.toUtf8(); }
    else if(const auto* l = std::get_if<ExpressionList>(&e.value)) list(*l);
}
int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    QFile f{QString::fromLocal8Bit(argv[1])};
    if(!f.open(QIODevice::ReadOnly)) return 2;
    const bool query = argv[2][0] == 'q';
    ScriptRegistry registry; registry.finalise();
    ScriptParser parser{&registry};
    parser.setCacheLimit(1);
    for(const QByteArray& rec : f.readAll().split('\x1e')) {
        const auto s = query ? parser.parseQuery(QString::fromUtf8(rec)) : parser.parse(QString::fromUtf8(rec));
        QByteArray out;
        for(const auto& e : s.expressions) { dump(e, out); out += '\x1c'; }
        for(const auto& e : s.errors) out += "E" + QByteArray::number(e.position) + ' ' + e.value.toUtf8() + ' ' + e.message.toUtf8() + '\x1c';
        std::fwrite(out.constData(), 1, out.size(), stdout); std::putchar('\x1e');
    }
}
