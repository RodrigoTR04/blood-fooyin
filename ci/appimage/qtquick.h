// See qtquick.cpp

#pragma once

#include <QObject>
#include <QPoint>
#include <QString>

class QWindow;

#define STUB_EXPORT __attribute__((visibility("default")))

class STUB_EXPORT QSGRendererInterface
{
public:
    enum GraphicsApi
    {
        Unknown
    };
};

class STUB_EXPORT QQuickStyle
{
public:
    static QString name();
    static void setStyle(const QString& style);
};

class QQuickItem;

class STUB_EXPORT QQuickWindow : public QObject
{
    Q_OBJECT

public:
    static void setGraphicsApi(QSGRendererInterface::GraphicsApi api);
    QQuickItem* contentItem() const;
};

class STUB_EXPORT QQuickItem : public QObject
{
    Q_OBJECT

public:
    bool isVisible() const;
    void polish();
    void setAcceptedMouseButtons(Qt::MouseButtons buttons);
    void ungrabMouse();
    QQuickWindow* window() const;

Q_SIGNALS:
    void visibleChanged();
};

class STUB_EXPORT QQuickRenderControl
{
public:
    static QWindow* renderWindowFor(QQuickWindow* window, QPoint* offset);
};
