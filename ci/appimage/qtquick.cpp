// Stands in for libQt6Quick and libQt6QuickControls2 in the AppImage.
//
// KDE's platform theme and the Breeze style link to these, which would bring in all of QtQuick and QML. fooyin only
// uses widgets, so all that they do with them is to choose a style for QtQuick, and to check if objects are QtQuick
// items. With this, the first does nothing, and the second is always false as it is with the real libraries.
//
// appimage-build.sh checks that nothing else is needed from the real libraries before replacing them.

#include "qtquick.h"

QString QQuickStyle::name()
{
    return {};
}

void QQuickStyle::setStyle(const QString& /*style*/) { }

void QQuickWindow::setGraphicsApi(QSGRendererInterface::GraphicsApi /*api*/) { }

QQuickItem* QQuickWindow::contentItem() const
{
    return nullptr;
}

bool QQuickItem::isVisible() const
{
    return false;
}

void QQuickItem::polish() { }

void QQuickItem::setAcceptedMouseButtons(Qt::MouseButtons /*buttons*/) { }

void QQuickItem::ungrabMouse() { }

QQuickWindow* QQuickItem::window() const
{
    return nullptr;
}

QWindow* QQuickRenderControl::renderWindowFor(QQuickWindow* /*window*/, QPoint* /*offset*/)
{
    return nullptr;
}

#include "moc_qtquick.cpp"
