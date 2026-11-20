/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

// The style reaches Qt Quick items (QML controls drawn by qqc2-desktop-style)
// only through this interface, so a widget program never maps libQt6Quick.
// breezequickitemsplugin.cpp implements it in a plugin that links Qt Quick;
// breezequickitems.cpp loads that plugin when the style first meets an item.

#include <QtPlugin>

class QObject;
class QWindow;

namespace Big
{

//* The calls into QQuickItem that have no meta-object route.
class QuickItemFunctions
{
public:
    virtual ~QuickItemFunctions() = default;

    //* Lets the content item of item's window take left presses and passes its events to filter.
    virtual void watchContentItem(QObject *item, QObject *filter) = 0;

    //* Releases item's mouse grab and returns the window the compositor moves, or nullptr.
    virtual QWindow *releaseForDrag(QObject *item) = 0;

    //* Schedules a repaint; a Qt Quick item redraws its texture in polish(), not update().
    virtual void polish(QObject *item) = 0;

    //* True when item is in a window nobody sees, such as a minimized one.
    virtual bool isInUnexposedWindow(QObject *item) = 0;
};

//* Whether object is a QQuickItem, read from its meta-object.
bool isQuickItem(const QObject *object);

//* The plugin's functions, loaded on the first call; nullptr when the plugin is missing.
QuickItemFunctions *quickItemFunctions();
}

#define BigQuickItemFunctions_iid "org.biglinux.big-qt-theme.QuickItemFunctions/1"
Q_DECLARE_INTERFACE(Big::QuickItemFunctions, BigQuickItemFunctions_iid)
