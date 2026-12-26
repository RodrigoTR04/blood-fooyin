// theme FILE...: for each theme file its name, its colours and the families of its fonts, or "refused" and why.
#include <gui/theme/fythemefile.h>
#include <QFile>
#include <QGuiApplication>
#include <QMetaEnum>
#include <QTextStream>
int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    const QGuiApplication app{argc, argv};
    QTextStream out{stdout};
    const auto roles = QMetaEnum::fromType<QPalette::ColorRole>();
    for(int i = 1; i < argc; ++i) {
        const auto theme = Fooyin::FyThemeFile::read(QString::fromLocal8Bit(argv[i]));
        if(!theme) { out << "refused\t" << theme.error() << "\n"; continue; }
        out << theme->name << "\t";
        for(auto it = theme->colours.cbegin(); it != theme->colours.cend(); ++it) out << int(it.key().group) << "." << roles.valueToKey(it.key().role) << "=" << it.value().name(QColor::HexArgb) << " ";
        out << "\t";
        for(auto it = theme->fonts.cbegin(); it != theme->fonts.cend(); ++it) out << it.key() << "=" << it.value().families().value(0) << ";";
        out << "\n";
    }
}
