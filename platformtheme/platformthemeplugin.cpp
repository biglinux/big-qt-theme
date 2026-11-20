/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "platformtheme.h"

#include <qpa/qplatformthemeplugin.h>

namespace Big
{
//* Qt's entry to the `big` platform theme. Qt asks for it by that name when
//* QT_QPA_PLATFORMTHEME holds it, and with no variable on the BigLinux desktops,
//* whose XDG_CURRENT_DESKTOP names (`big-compositor:big`, `big:KDE`) Qt turns
//* into the theme names to try.
class PlatformThemePlugin : public QPlatformThemePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QPlatformThemeFactoryInterface_iid FILE "platformtheme.json")

public:
    QPlatformTheme *create(const QString &, const QStringList &) override
    {
        // Plasma keeps its own theme: after a null answer Qt tries the next
        // name, which on a desktop named KDE alone is `kde`.
        const QStringList desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':'), Qt::SkipEmptyParts);
        if (desktops.contains(QLatin1String("KDE"), Qt::CaseInsensitive) && !desktops.contains(QLatin1String("big"), Qt::CaseInsensitive)) {
            return nullptr;
        }
        return new PlatformTheme;
    }
};

}

#include "platformthemeplugin.moc"
