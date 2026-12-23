// How the C++ version's splitter shares out its room. Each line of standard input has the gap, the first width, the
// width it's changed to, the edge that's dragged and where to, and then `size locked min max` for each child.
#include "fysplitter.h"
#include "splitterstate.h"
#include <QApplication>
#include <QTextStream>

using namespace Fooyin;

class Splitter : public FySplitter
{
public:
    using FySplitter::FySplitter;
    using FySplitter::moveSplitter;
};

int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app{argc, argv};
    QTextStream in{stdin}, out{stdout};
    const auto say = [&](FySplitter& s) {
        const auto sizes = s.sizes();
        for(int i = 0; i < s.count(); ++i) {
            out << s.widget(i)->geometry().x() << ',' << sizes[i] << ' ';
        }
        out << '\t';
    };
    for(QString line = in.readLine(); !line.isNull(); line = in.readLine()) {
        const auto n = line.split(' ');
        const auto at = [&](int i) { return n[i].toInt(); };
        // As a window it wouldn't get smaller or larger than what's in it.
        QWidget window;
        window.setAttribute(Qt::WA_DontShowOnScreen);
        window.resize(5000, 100);
        Splitter s{Qt::Horizontal, &window};
        const auto resize = [&](int width) {
            s.setMinimumSize(1, 1);
            s.setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
            s.resize(width, 50);
        };
        s.setFrameShape(QFrame::NoFrame);
        s.setLayoutDirection(Qt::LeftToRight);
        s.setChildrenCollapsible(false);
        s.setHandleWidth(at(0));
        QList<int> sizes;
        for(int i = 5; i + 3 < n.size(); i += 4) {
            auto* w = new QWidget;
            w->setMinimumWidth(at(i + 2));
            w->setMaximumWidth(at(i + 3));
            w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            s.addWidget(w);
            sizes.append(at(i));
        }
        window.show();
        resize(at(1));
        // As when a layout is loaded.
        SplitterState state;
        state.sizes               = sizes;
        state.childrenCollapsible = false;
        state.handleWidth         = at(0);
        state.orientation         = Qt::Horizontal;
        s.restoreState(encodeSplitterState(state));
        resize(at(1));
        for(int i = 0; i < s.count(); ++i) {
            if(at(5 + 4 * i + 1)) s.setLocked(i, true);
        }
        say(s);
        resize(at(2));
        say(s);
        if(at(3) > 0) s.moveSplitter(at(4), at(3));
        say(s);
        out << '\n';
    }
}
