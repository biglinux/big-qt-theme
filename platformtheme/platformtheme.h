/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QtGlobal>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QtThemeSupport/private/qgenericunixthemes_p.h>
#else
#include <private/qgenericunixtheme_p.h>
#endif

#include <memory>

namespace Big
{
class FileChooserPortal;
class KdeGlobals;

//* The `big` platform theme: a Qt program gets the palette, fonts, icons and
//* widget style kdeglobals names, as under Plasma's `kde` theme, without
//* Plasma's libraries, and its file dialogs from the desktop's portal. Qt's
//* generic Unix theme under it supplies what no desktop setting decides: the
//* tray icon and menu bar over D-Bus and the icon search paths.
class PlatformTheme : public QGenericUnixTheme
{
public:
    PlatformTheme();
    ~PlatformTheme() override;

    QVariant themeHint(ThemeHint hint) const override;
    const QPalette *palette(Palette type = SystemPalette) const override;
    const QFont *font(Font type = SystemFont) const override;
    QIconEngine *createIconEngine(const QString &iconName) const override;
    bool usePlatformNativeDialog(DialogType type) const override;
    QPlatformDialogHelper *createPlatformDialogHelper(DialogType type) const override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    Qt::ColorScheme colorScheme() const override;
#endif

private:
    const std::unique_ptr<KdeGlobals> m_kdeGlobals;
    const std::unique_ptr<FileChooserPortal> m_fileChooser;
};

}
