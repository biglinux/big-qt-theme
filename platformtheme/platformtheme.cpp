/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "platformtheme.h"

#include "kdeglobals.h"
#include "portalfiledialog.h"

#include <KIconEngine>
#include <KIconLoader>

#include <QApplication>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QPalette>

namespace Big
{
namespace
{
// The Qt Quick Controls style of the desktop, for a program that names none:
// KDE's widget-drawn one where there are widgets to draw with, else Breeze.
// Plasma's theme names them through QQuickStyle; the variable does it without
// linking Qt Quick. Qt refuses to load QML under a style that is not
// installed, so the style is named only where its module is found.
void nameQuickControlsStyle()
{
    if (qEnvironmentVariableIsSet("QT_QUICK_CONTROLS_STYLE")) {
        return;
    }
    const bool widgets = qobject_cast<QApplication *>(QCoreApplication::instance());
    const QString module = widgets ? QStringLiteral("/org/kde/desktop/qmldir") : QStringLiteral("/org/kde/breeze/qmldir");
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QStringList importPaths{QLibraryInfo::location(QLibraryInfo::Qml2ImportsPath)};
#else
    QStringList importPaths{QLibraryInfo::path(QLibraryInfo::QmlImportsPath)};
#endif
    importPaths += qEnvironmentVariable("QML_IMPORT_PATH").split(QLatin1Char(':'), Qt::SkipEmptyParts);
    importPaths += qEnvironmentVariable("QML2_IMPORT_PATH").split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &importPath : std::as_const(importPaths)) {
        if (QFileInfo::exists(importPath + module)) {
            qputenv("QT_QUICK_CONTROLS_STYLE", widgets ? "org.kde.desktop" : "org.kde.breeze");
            return;
        }
    }
}
}

PlatformTheme::PlatformTheme()
    : m_kdeGlobals(std::make_unique<KdeGlobals>())
    , m_fileChooser(std::make_unique<FileChooserPortal>())
{
    nameQuickControlsStyle();
}

PlatformTheme::~PlatformTheme() = default;

QVariant PlatformTheme::themeHint(ThemeHint hint) const
{
    // Asked of the icon loader only once a tool bar needs it: the loader reads
    // the icon theme's index when made.
    if (hint == ToolBarIconSize) {
        return KIconLoader::global()->currentSize(KIconLoader::MainToolbar);
    }
    const QVariant configured = m_kdeGlobals->hint(hint);
    return configured.isValid() ? configured : QGenericUnixTheme::themeHint(hint);
}

const QPalette *PlatformTheme::palette(Palette type) const
{
    return type == SystemPalette ? m_kdeGlobals->palette() : QGenericUnixTheme::palette(type);
}

const QFont *PlatformTheme::font(Font type) const
{
    return m_kdeGlobals->font(type);
}

QIconEngine *PlatformTheme::createIconEngine(const QString &iconName) const
{
    // KIconEngine recolours symbolic icons to the palette; Qt's own leaves
    // them the colour the file has.
    return new KIconEngine(iconName, KIconLoader::global());
}

bool PlatformTheme::usePlatformNativeDialog(DialogType type) const
{
    return type == FileDialog ? m_fileChooser->version() > 0 : QGenericUnixTheme::usePlatformNativeDialog(type);
}

QPlatformDialogHelper *PlatformTheme::createPlatformDialogHelper(DialogType type) const
{
    // Without a file chooser in the portal, Qt draws its own dialog.
    if (type == FileDialog && m_fileChooser->version() > 0) {
        return new PortalFileDialog(m_fileChooser.get());
    }
    return QGenericUnixTheme::createPlatformDialogHelper(type);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
Qt::ColorScheme PlatformTheme::colorScheme() const
{
    // The threshold xdg-desktop-portal-kde answers the portal's colour scheme by.
    return qGray(m_kdeGlobals->palette()->window().color().rgb()) < 192 ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light;
}
#endif

}
