/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezequickitems.h"
#include "breeze_logging.h"

#include <QObject>
#include <QPluginLoader>

namespace Big
{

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
    // A relative name is searched in every Qt plugin path, QT_PLUGIN_PATH first.
    static QuickItemFunctions *const functions = []() -> QuickItemFunctions * {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QPluginLoader loader(QStringLiteral("big-qt-theme/big-qt-theme6-quick"));
#else
        QPluginLoader loader(QStringLiteral("big-qt-theme/big-qt-theme5-quick"));
#endif
        auto loaded = qobject_cast<QuickItemFunctions *>(loader.instance());
        if (!loaded) {
            qCWarning(BIG_QT_THEME) << "Qt Quick helper not loaded, QML controls run without busy animation and window drag:" << loader.errorString();
        }
        return loaded;
    }();
    return functions;
}
}
