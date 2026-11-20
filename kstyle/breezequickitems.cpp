/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezequickitems.h"
#include "breeze_logging.h"

#include <QDir>
#include <QFileInfo>
#include <QObject>
#include <QPluginLoader>
#include <QStringList>

#include <dlfcn.h>

namespace Big
{

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
constexpr QLatin1String quickHelperName("big-qt-theme/big-qt-theme6-quick");
#else
constexpr QLatin1String quickHelperName("big-qt-theme/big-qt-theme5-quick");
#endif

// A Flatpak KStyle extension has only its styles/ files linked into the runtime's
// plugin path, so the helper is found from the style's real file, after symlinks.
static QString quickHelperBesideStyle()
{
    Dl_info info;
    if (!dladdr(reinterpret_cast<const void *>(&quickHelperBesideStyle), &info) || !info.dli_fname) {
        return {};
    }
    const QString stylePath = QFileInfo(QFile::decodeName(info.dli_fname)).canonicalFilePath();
    if (stylePath.isEmpty()) {
        return {};
    }
    return QDir::cleanPath(QFileInfo(stylePath).absolutePath() + QStringLiteral("/../") + quickHelperName);
}

bool isQuickItem(const QObject *object)
{
    if (!object) {
        return false;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return object->isQuickItemType();
#else
    return !object->isWidgetType() && object->inherits("QQuickItem");
#endif
}

QuickItemFunctions *quickItemFunctions()
{
    // The relative name is searched in every Qt plugin path, QT_PLUGIN_PATH first.
    static QuickItemFunctions *const functions = []() -> QuickItemFunctions * {
        QStringList errors;
        for (const QString &name : {quickHelperBesideStyle(), QString(quickHelperName)}) {
            if (name.isEmpty()) {
                continue;
            }
            QPluginLoader loader(name);
            if (auto loaded = qobject_cast<QuickItemFunctions *>(loader.instance())) {
                return loaded;
            }
            errors.append(loader.errorString());
        }
        qCWarning(BIG_QT_THEME) << "Qt Quick helper not loaded, QML controls run without busy animation and window drag:" << errors;
        return nullptr;
    }();
    return functions;
}
}
