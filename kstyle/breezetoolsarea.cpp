#include "breezetoolsarea.h"
#include "breezemetrics.h"
#include "breezepropertynames.h"
#include "breezetranslucentbackground.h"

#include <QMainWindow>
#include <QMdiArea>
#include <QMenuBar>
#include <QObject>
#include <QToolBar>
#include <QWidget>

namespace Big
{
ToolsArea::ToolsArea(std::shared_ptr<Renderer> renderer)
    : QObject()
    , _renderer(renderer)
{
}

ToolsArea::~ToolsArea()
{
}

void ToolsArea::appendIfNotAlreadyExists(const QMainWindow *window, const QPointer<QToolBar> &toolBar)
{
    const auto windowIt = std::find_if(_windows.begin(), _windows.end(), [window](const WindowToolBars &windowToolBars) {
        return window == windowToolBars.window;
    });
    if (windowIt != _windows.end()) {
        if (!windowIt->toolBars.contains(toolBar)) {
            windowIt->toolBars.append(toolBar);
        }
    } else {
        _windows.emplace_back(WindowToolBars{window, {toolBar}});
        connect(window, &QObject::destroyed, this, [this, window] {
            removeWindow(window);
        });
    }
}

void ToolsArea::removeWindowToolBar(const QMainWindow *window, const QPointer<QToolBar> &toolBar)
{
    const auto windowIt = std::find_if(_windows.begin(), _windows.end(), [window](const WindowToolBars &windowToolBars) {
        return window == windowToolBars.window;
    });
    if (windowIt != _windows.end()) {
        windowIt->toolBars.removeAll(toolBar);
    }
}

void ToolsArea::removeWindow(const QMainWindow *window)
{
    std::erase_if(_windows, [window](const WindowToolBars &windowToolBars) {
        return window == windowToolBars.window;
    });
}

void ToolsArea::doTranslucency(QMainWindow *win, bool on)
{
    // A window takes or drops its alpha channel only at creation: one already
    // shown keeps it, so that it can show the desktop again.
    if (win->testAttribute(Qt::WA_WState_Created)) {
        return;
    }
    if (on) {
        setTranslucentBackground(win);
    } else if (!(AdwaitaMetrics::windowsTakeAlphaChannel() && _renderer->compositingActive())) {
        // The style keeps a window translucent for its own opacity (Style::polish).
        restoreBackground(win);
    }
}

QRect ToolsArea::toolsAreaRect(const QMainWindow &window) const

{
    int itemHeight = window.menuWidget() ? window.menuWidget()->height() : 0;
    const auto windowIt = std::find_if(_windows.begin(), _windows.end(), [&window](const WindowToolBars &windowToolBars) {
        return &window == windowToolBars.window;
    });
    if (windowIt != _windows.end()) {
        for (auto item : windowIt->toolBars) {
            if (!item.isNull() && item->isVisible() && window.toolBarArea(item) == Qt::TopToolBarArea) {
                itemHeight = qMax(item->mapTo(&window, item->rect().bottomLeft()).y(), itemHeight);
            }
        }
    }
    if (itemHeight > 0) {
        itemHeight += 1;
    }

    return QRect(0, 0, window.width(), itemHeight);
}

QList<QRect> ToolsArea::sideToolBarRects(const QMainWindow &window) const
{
    QList<QRect> rects;
    const auto windowIt = std::find_if(_windows.begin(), _windows.end(), [&window](const WindowToolBars &windowToolBars) {
        return &window == windowToolBars.window;
    });
    if (windowIt == _windows.end()) {
        return rects;
    }
    for (const auto &item : windowIt->toolBars) {
        if (!item.isNull() && item->isVisible() && !item->isFloating() && (window.toolBarArea(item) & (Qt::LeftToolBarArea | Qt::RightToolBarArea))) {
            rects.append(QRect(item->mapTo(&window, QPoint(0, 0)), item->size()));
        }
    }
    return rects;
}

bool ToolsArea::tryRegisterToolBar(QPointer<const QMainWindow> window, QPointer<QWidget> widget)
{
    Q_ASSERT(!widget.isNull());
    doTranslucency(const_cast<QMainWindow *>(window.data()), _translucent);

    QPointer<QToolBar> toolbar;
    if (!(toolbar = qobject_cast<QToolBar *>(widget))) {
        return false;
    }

    // Bars down a window's side continue the title bar as the top ones do.
    if (window->toolBarArea(toolbar) & (Qt::TopToolBarArea | Qt::LeftToolBarArea | Qt::RightToolBarArea)) {
        widget->setProperty("breeze_has_toolsarea_palette", true);
        QMargins margins = widget->contentsMargins();
        margins.setBottom(window->toolBarArea(toolbar) == Qt::TopToolBarArea ? 2 : 0);
        widget->setContentsMargins(margins);
        widget->setPalette(palette());
        appendIfNotAlreadyExists(window, toolbar);
        return true;
    }

    return false;
}

void ToolsArea::configUpdated()
{
    _palette = KColorScheme::createApplicationPalette(_renderer->colorSchemeConfig());

    _colorSchemeHasHeaderColor = KColorScheme::isColorSetSupported(_renderer->colorSchemeConfig(), KColorScheme::Header);

    bool translucent = false;

    if (_colorSchemeHasHeaderColor) {
        KColorScheme active = KColorScheme(QPalette::Active, KColorScheme::Header, _renderer->colorSchemeConfig());
        KColorScheme inactive = KColorScheme(QPalette::Inactive, KColorScheme::Header, _renderer->colorSchemeConfig());
        KColorScheme disabled = KColorScheme(QPalette::Disabled, KColorScheme::Header, _renderer->colorSchemeConfig());

        _palette.setBrush(QPalette::Active, QPalette::Window, active.background());
        _palette.setBrush(QPalette::Active, QPalette::WindowText, active.foreground());
        _palette.setBrush(QPalette::Disabled, QPalette::Window, disabled.background());
        _palette.setBrush(QPalette::Disabled, QPalette::WindowText, disabled.foreground());
        _palette.setBrush(QPalette::Inactive, QPalette::Window, inactive.background());
        _palette.setBrush(QPalette::Inactive, QPalette::WindowText, inactive.foreground());
    }

    // The tools area continues the title bar, active and inactive, in its color
    // and text (Renderer::titleBarColor); the bar's opacity only where asked.
    const bool barOpacity = _renderer->decorationConfig()->applyOpacityToHeader();
    for (const bool active : {true, false}) {
        const auto group = active ? QPalette::Active : QPalette::Inactive;
        if (QColor bar = _renderer->titleBarColor(active); bar.isValid()) {
            if (!barOpacity) {
                bar.setAlpha(255);
            }
            _palette.setColor(group, QPalette::Window, bar);
        }
        if (const QColor text = _renderer->titleBarTextColor(active); text.isValid()) {
            for (const auto role : {QPalette::WindowText, QPalette::ButtonText, QPalette::Text}) {
                _palette.setColor(group, role, text);
            }
        }
    }

    if (barOpacity
        && (_palette.color(QPalette::Active, QPalette::Window).alpha() < 255 || _palette.color(QPalette::Inactive, QPalette::Window).alpha() < 255
            || _palette.color(QPalette::Disabled, QPalette::Window).alpha() < 255)) {
        translucent = true;
    }

    if (translucent != _translucent) {
        if (translucent)
            becomeTransparent();
        else
            becomeOpaque();
    }
    _translucent = translucent;

    for (const WindowToolBars &windowToolBars : _windows) {
        for (const auto &toolbar : windowToolBars.toolBars) {
            if (!toolbar.isNull()) {
                toolbar->setProperty("breeze_has_toolsarea_palette", true);
                toolbar->setPalette(_palette);
                toolbar->update();
            }
        }
        if (QMenuBar *menuBar = windowToolBars.window->menuBar()) {
            menuBar->setProperty("breeze_has_toolsarea_palette", true);
            menuBar->setPalette(_palette);
            menuBar->update();
        }
        const_cast<QMainWindow *>(windowToolBars.window)->update();
    }
}

void ToolsArea::becomeOpaque()
{
    for (auto windowToolBar : _windows) {
        doTranslucency(const_cast<QMainWindow *>(windowToolBar.window), false);
    }
}

void ToolsArea::becomeTransparent()
{
    for (auto windowToolBar : _windows) {
        doTranslucency(const_cast<QMainWindow *>(windowToolBar.window), true);
    }
}

void ToolsArea::registerWidget(QWidget *widget)
{
    Q_ASSERT(widget);
    auto ptr = QPointer<QWidget>(widget);

    QPointer<const QMainWindow> mainWindow = qobject_cast<QMainWindow *>(ptr);

    if (mainWindow && mainWindow.data() == mainWindow->window()) {
        const auto toolBars = mainWindow->findChildren<QToolBar *>(QString(), Qt::FindDirectChildrenOnly);
        for (auto *toolBar : toolBars) {
            tryRegisterToolBar(mainWindow, toolBar);
        }

        // menuWidget(), as menuBar() would give a window without one an empty bar.
        if (auto menuBar = qobject_cast<QMenuBar *>(mainWindow->menuWidget())) {
            menuBar->setProperty("breeze_has_toolsarea_palette", true);
            menuBar->setPalette(_palette);
        }

        return;
    }

    auto parent = ptr;

    while (parent != nullptr) {
        if (qobject_cast<QMdiArea *>(parent) || qobject_cast<QDockWidget *>(parent)) {
            break;
        }
        if (auto window = qobject_cast<QMainWindow *>(parent)) {
            mainWindow = window;
        }
        parent = parent->parentWidget();
    }
    if (mainWindow == nullptr) {
        return;
    }
    if (mainWindow.data() != mainWindow->window()) {
        return;
    }
    tryRegisterToolBar(mainWindow, widget);
}

void ToolsArea::unregisterWidget(QWidget *widget)
{
    Q_ASSERT(widget);

    if (widget->property("breeze_has_toolsarea_palette").toBool()) {
        widget->setPalette({});
        if (qobject_cast<QToolBar *>(widget)) {
            QMargins margins = widget->contentsMargins();
            margins.setBottom(0);
            widget->setContentsMargins(margins);
        }
    }

    auto ptr = QPointer<QWidget>(widget);

    if (QPointer<const QMainWindow> window = qobject_cast<QMainWindow *>(ptr)) {
        removeWindow(window);
        return;
    } else if (QPointer<QToolBar> toolbar = qobject_cast<QToolBar *>(ptr)) {
        auto parent = ptr;
        QPointer<const QMainWindow> mainWindow = nullptr;
        while (parent != nullptr) {
            if (qobject_cast<QMainWindow *>(parent)) {
                mainWindow = qobject_cast<QMainWindow *>(parent);
                break;
            }
            parent = parent->parentWidget();
        }
        if (mainWindow == nullptr) {
            return;
        }
        removeWindowToolBar(mainWindow, toolbar);
    }
}

bool Big::ToolsArea::hasHeaderColors()
{
    return _colorSchemeHasHeaderColor;
}
}
