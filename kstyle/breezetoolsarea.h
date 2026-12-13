#pragma once

#include "breezerenderer.h"
#include "breezestyle.h"
#include <QObject>

namespace Big
{
class ToolsArea;

//* The tools area under a title bar: which tool bars form it, and its palette.
class ToolsArea : public QObject
{
    Q_OBJECT

private:
    void doTranslucency(QMainWindow *win, bool on);
    std::shared_ptr<Renderer> _renderer;
    struct WindowToolBars {
        const QMainWindow *window;
        QVector<QPointer<QToolBar>> toolBars;
    };
    std::vector<WindowToolBars> _windows;
    QPalette _palette = QPalette();
    bool _colorSchemeHasHeaderColor;
    bool _translucent = false;

    void appendIfNotAlreadyExists(const QMainWindow *window, const QPointer<QToolBar> &toolBar);
    void removeWindowToolBar(const QMainWindow *window, const QPointer<QToolBar> &toolBar);
    void removeWindow(const QMainWindow *window);

protected:
    bool tryRegisterToolBar(QPointer<const QMainWindow> window, QPointer<QWidget> widget);

public:
    explicit ToolsArea(std::shared_ptr<Renderer> renderer);
    ~ToolsArea();

    void configUpdated();

    const QPalette &palette() const
    {
        return _palette;
    }

    void registerWidget(QWidget *widget);
    void unregisterWidget(QWidget *widget);

    QRect toolsAreaRect(const QMainWindow &window) const;
    //* The window's visible tool bars down its sides, in its coordinates.
    QList<QRect> sideToolBarRects(const QMainWindow &window) const;

    bool hasHeaderColors();

    // sets the translucency of a window for translucent tools area purposes
    void becomeTransparent();
    void becomeOpaque();
};
}
