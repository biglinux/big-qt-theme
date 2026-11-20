/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <KSharedConfig>

#include <QFont>
#include <QHash>
#include <QObject>
#include <QPalette>
#include <QStringList>
#include <QVariant>

#include <qpa/qplatformtheme.h>

#include <array>
#include <optional>

namespace Big
{
//* What kdeglobals says about the look of a program: the colour scheme as a
//* palette, the fonts and the hints Qt asks its platform theme for. BigStyle
//* and Plasma's settings write that file and announce it with
//* org.kde.KGlobalSettings.notifyChange, on which this reads it again and has
//* Qt restyle the program when something in it differs.
class KdeGlobals : public QObject
{
    Q_OBJECT

public:
    KdeGlobals();

    const QPalette *palette() const
    {
        return &m_look.palette;
    }

    const QFont *font(QPlatformTheme::Font type);

    //* invalid for a hint kdeglobals has no say in
    QVariant hint(QPlatformTheme::ThemeHint hint) const
    {
        return m_look.hints.value(hint);
    }

private Q_SLOTS:
    void followSessionBus();
    void reload();
    void queueRestyle();
    void restyle();

private:
    enum FontRole {
        GeneralFont,
        FixedFont,
        ToolBarFont,
        MenuFont,
        WindowTitleFont,
        SmallestReadableFont,
        FontRoleCount,
    };

    struct Look {
        QPalette palette;
        QHash<int, QVariant> hints;
        //* Qt 5 has no hint for it, only the application attribute
        bool showIconsInMenus = true;
        //* as kdeglobals holds them, one per FontRole and empty where it names none
        std::array<QString, FontRoleCount> fontDescriptions;

        bool operator==(const Look &other) const
        {
            return palette == other.palette && hints == other.hints && showIconsInMenus == other.showIconsInMenus && fontDescriptions == other.fontDescriptions;
        }
    };

    Look readLook() const;
    QString widgetStyle() const
    {
        return hint(QPlatformTheme::StyleNames).toStringList().constFirst();
    }

    KSharedConfig::Ptr m_config;
    Look m_look;
    //* Built on first use: a QFont made while Qt builds the theme asks the
    //* application for its default font, which Qt has yet to take from here.
    std::array<std::optional<QFont>, FontRoleCount> m_fonts;
    bool m_restyleQueued = false;
};

}
