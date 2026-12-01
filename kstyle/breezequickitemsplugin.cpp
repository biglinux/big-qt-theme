/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// The only code of the style that links Qt Quick; breezequickitems.cpp loads it
// on the first QML control the style draws.

#include "breezequickitems.h"

#include <QObject>
#include <QQuickItem>
#include <QQuickRenderControl>
#include <QQuickWindow>

namespace Big
{

class QuickItemsPlugin : public QObject, public QuickItemFunctions
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID BigQuickItemFunctions_iid)
    Q_INTERFACES(Big::QuickItemFunctions)

public:
    void watchContentItem(QObject *item, QObject *filter) override
    {
        QQuickWindow *window = windowOf(item);
        QQuickItem *contentItem = window ? window->contentItem() : nullptr;
        if (!contentItem) {
            return;
        }
        contentItem->setAcceptedMouseButtons(Qt::LeftButton);
        contentItem->removeEventFilter(filter);
        contentItem->installEventFilter(filter);
    }

    QWindow *releaseForDrag(QObject *item) override
    {
        auto quickItem = qobject_cast<QQuickItem *>(item);
        if (!quickItem) {
            return nullptr;
        }
        quickItem->ungrabMouse();
        QQuickWindow *window = quickItem->window();
        if (!window) {
            return nullptr;
        }
        // A QQuickWidget renders offscreen; the window on screen is its render window.
        QWindow *renderWindow = QQuickRenderControl::renderWindowFor(window);
        return renderWindow ? renderWindow : window;
    }

    void polish(QObject *item) override
    {
        if (auto quickItem = qobject_cast<QQuickItem *>(item)) {
            quickItem->polish();
        }
    }

    bool isInUnexposedWindow(QObject *item) override
    {
        QQuickWindow *window = windowOf(item);
        if (!window) {
            return false;
        }
        // A QQuickWidget's window is offscreen and never exposed; its render
        // window is the one on screen.
        const QWindow *renderWindow = QQuickRenderControl::renderWindowFor(window);
        return !(renderWindow ? renderWindow : window)->isExposed();
    }

private:
    static QQuickWindow *windowOf(QObject *item)
    {
        auto quickItem = qobject_cast<QQuickItem *>(item);
        return quickItem ? quickItem->window() : nullptr;
    }
};
}

#include "breezequickitemsplugin.moc"
