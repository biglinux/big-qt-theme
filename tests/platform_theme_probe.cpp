/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// Starts a widget program the way any other starts, shows one window, and
// prints as JSON the class of the platform theme Qt chose and the libraries
// the process mapped. Qt chooses the theme once, while the application is
// built, so each desktop a test asks about needs a process of its own.

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPushButton>
#include <QSet>
#include <QTest>

#include <private/qguiapplication_p.h>
#include <qpa/qplatformtheme.h>

#include <cstdio>
#include <cstdlib>
#include <cxxabi.h>
#include <typeinfo>

static QString themeClassName()
{
    const QPlatformTheme &theme = *QGuiApplicationPrivate::platformTheme();
    int status = 0;
    char *demangled = abi::__cxa_demangle(typeid(theme).name(), nullptr, nullptr, &status);
    const QString name = QString::fromLatin1(status == 0 ? demangled : typeid(theme).name());
    std::free(demangled);
    return name;
}

static QJsonArray mappedLibraries()
{
    QSet<QString> names;
    QFile maps(QStringLiteral("/proc/self/maps"));
    if (maps.open(QIODevice::ReadOnly)) {
        // procfs reports no size, so there is no end to test for before reading.
        const QList<QByteArray> lines = maps.readAll().split('\n');
        for (const QByteArray &line : lines) {
            const int path = line.indexOf('/');
            if (path >= 0) {
                names.insert(QFileInfo(QString::fromLocal8Bit(line.mid(path))).fileName());
            }
        }
    }
    QStringList sorted = names.values();
    sorted.sort();
    return QJsonArray::fromStringList(sorted);
}

int main(int argc, char **argv)
{
    QApplication application(argc, argv);
    QPushButton button(QStringLiteral("probe"));
    button.show();

    if (!QTest::qWaitForWindowExposed(&button)) {
        std::fputs("the probe's window was never exposed\n", stderr);
        return 1;
    }

    const QJsonObject report{
        {QStringLiteral("theme"), themeClassName()},
        {QStringLiteral("libraries"), mappedLibraries()},
    };
    std::fputs(QJsonDocument(report).toJson(QJsonDocument::Compact).constData(), stdout);
    return 0;
}
