/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

// The style's translucent surfaces: windows, docks, menus, tooltips, combo
// popups (breezestyle.cpp) and the tools area of a main window
// (breezetoolsarea.cpp). Unpolish gives each widget its own attributes back.

#include <QVariant>
#include <QWidget>

namespace Big
{
//* WA_TranslucentBackground and WA_NoSystemBackground as the widget had them first.
constexpr auto OriginalBackgroundProperty = "_bigOriginalBackground";

//* Lets the desktop show through the widget, remembering the attributes it had the first time.
inline void setTranslucentBackground(QWidget *widget)
{
    if (!widget->property(OriginalBackgroundProperty).isValid()) {
        widget->setProperty(OriginalBackgroundProperty,
                            QVariantList{widget->testAttribute(Qt::WA_TranslucentBackground), widget->testAttribute(Qt::WA_NoSystemBackground)});
    }
    widget->setAttribute(Qt::WA_TranslucentBackground);
}

//* Qt sets WA_NoSystemBackground with WA_TranslucentBackground but never clears it, so both are given back.
inline void restoreBackground(QWidget *widget)
{
    const QVariantList original = widget->property(OriginalBackgroundProperty).toList();
    if (original.size() != 2) {
        return;
    }
    widget->setAttribute(Qt::WA_TranslucentBackground, original[0].toBool());
    widget->setAttribute(Qt::WA_NoSystemBackground, original[1].toBool());
    widget->setProperty(OriginalBackgroundProperty, QVariant());
}
}
