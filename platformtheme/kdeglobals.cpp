/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kdeglobals.h"

#include <KColorScheme>
#include <KConfigGroup>

#include <QApplication>
#include <QDBusConnection>
#include <QSize>

#include <qpa/qplatformdialoghelper.h>
#include <qpa/qwindowsysteminterface.h>

namespace Big
{
namespace
{
struct FontSetting {
    const char *group;
    const char *key;
    const char *family;
    int pointSize;
    QFont::StyleHint styleHint;
};

// One per KdeGlobals::FontRole, in its order. The fallbacks are Plasma's.
constexpr FontSetting FontSettings[] = {
    {"General", "font", "Noto Sans", 10, QFont::SansSerif},
    {"General", "fixed", "Hack", 10, QFont::Monospace},
    {"General", "toolBarFont", "Noto Sans", 10, QFont::SansSerif},
    {"General", "menuFont", "Noto Sans", 10, QFont::SansSerif},
    {"WM", "activeFont", "Noto Sans", 10, QFont::SansSerif},
    {"General", "smallestReadableFont", "Noto Sans", 8, QFont::SansSerif},
};

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
// kdeglobals holds the description Qt 6 writes: 16 fields or more, the weight
// on the OpenType scale. Qt 5 refuses it whole; this is the same font in the
// 10 or 11 fields Qt 5 reads, weight on its own scale and the style name last.
QString qt5FontDescription(const QString &description)
{
    QStringList fields = description.split(QLatin1Char(','));
    if (fields.size() < 16) {
        return description;
    }
    static constexpr int legacyWeights[] =
        {QFont::Thin, QFont::ExtraLight, QFont::Light, QFont::Normal, QFont::Medium, QFont::DemiBold, QFont::Bold, QFont::ExtraBold, QFont::Black};
    const int hundreds = qBound(1, (fields.at(4).toInt() + 50) / 100, 9);
    const QString styleName = fields.value(16);
    fields.erase(fields.begin() + 10, fields.end());
    fields[4] = QString::number(legacyWeights[hundreds - 1]);
    if (!styleName.isEmpty()) {
        fields.append(styleName);
    }
    return fields.join(QLatin1Char(','));
}
#endif

Qt::ToolButtonStyle toolButtonStyle(const QString &configured)
{
    const QString style = configured.toLower();
    if (style == QLatin1String("textbesideicon") || style == QLatin1String("icontextright")) {
        return Qt::ToolButtonTextBesideIcon;
    }
    if (style == QLatin1String("textundericon") || style == QLatin1String("icontextbottom")) {
        return Qt::ToolButtonTextUnderIcon;
    }
    if (style == QLatin1String("textonly")) {
        return Qt::ToolButtonTextOnly;
    }
    return Qt::ToolButtonIconOnly;
}
}

KdeGlobals::KdeGlobals()
    : m_config(KSharedConfig::openConfig())
    , m_look(readLook())
{
    QCoreApplication::setAttribute(Qt::AA_DontShowIconsInMenus, !m_look.showIconsInMenus);
    // Queued, so the bus is reached after the application is built.
    QMetaObject::invokeMethod(this, "followSessionBus", Qt::QueuedConnection);
}

void KdeGlobals::followSessionBus()
{
    // Any program on the bus may send these signals. Nothing they carry is
    // used: the first only has the files read again.
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(QString(), QStringLiteral("/KGlobalSettings"), QStringLiteral("org.kde.KGlobalSettings"), QStringLiteral("notifyChange"), this, SLOT(reload()));
    // KIconLoader loads the icon set again on this one, and nothing repaints
    // with it unless a restyle follows.
    bus.connect(QString(), QStringLiteral("/KIconLoader"), QStringLiteral("org.kde.KIconLoader"), QStringLiteral("iconChanged"), this, SLOT(queueRestyle()));
}

void KdeGlobals::reload()
{
    m_config->reparseConfiguration();
    Look look = readLook();
    // One change is announced several times over, once per kind of setting.
    if (look == m_look) {
        return;
    }
    const QString previousStyle = widgetStyle();
    m_look = std::move(look);
    m_fonts = {};
    QCoreApplication::setAttribute(Qt::AA_DontShowIconsInMenus, !m_look.showIconsInMenus);

    // A style the program chose for itself stays until the desktop's changes,
    // and one QT_STYLE_OVERRIDE names stays whatever the desktop's is.
    if (widgetStyle() != previousStyle && qobject_cast<QApplication *>(QCoreApplication::instance()) && qEnvironmentVariableIsEmpty("QT_STYLE_OVERRIDE")) {
        QApplication::setStyle(widgetStyle());
    }

    queueRestyle();
}

void KdeGlobals::queueRestyle()
{
    // Queued behind the signals already delivered, KIconLoader's among them,
    // so one apply of BigStyle restyles the program once.
    if (!m_restyleQueued) {
        m_restyleQueued = true;
        QMetaObject::invokeMethod(this, "restyle", Qt::QueuedConnection);
    }
}

void KdeGlobals::restyle()
{
    m_restyleQueued = false;
    // Qt takes the palette, fonts, icon theme and hints from the theme anew.
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QWindowSystemInterface::handleThemeChange(nullptr);
#else
    QWindowSystemInterface::handleThemeChange();
#endif
}

const QFont *KdeGlobals::font(QPlatformTheme::Font type)
{
    FontRole role = GeneralFont;
    switch (type) {
    case QPlatformTheme::MenuFont:
    case QPlatformTheme::MenuBarFont:
    case QPlatformTheme::MenuItemFont:
        role = MenuFont;
        break;
    case QPlatformTheme::TitleBarFont:
    case QPlatformTheme::MdiSubWindowTitleFont:
    case QPlatformTheme::DockWidgetTitleFont:
        role = WindowTitleFont;
        break;
    case QPlatformTheme::SmallFont:
    case QPlatformTheme::MiniFont:
        role = SmallestReadableFont;
        break;
    case QPlatformTheme::FixedFont:
        role = FixedFont;
        break;
    case QPlatformTheme::ToolButtonFont:
        role = ToolBarFont;
        break;
    default:
        break;
    }

    std::optional<QFont> &font = m_fonts[role];
    if (!font) {
        const FontSetting &setting = FontSettings[role];
        font.emplace(QLatin1String(setting.family), setting.pointSize);
        font->setStyleHint(setting.styleHint);
        const QString &description = m_look.fontDescriptions[role];
        if (!description.isEmpty()) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
            font->fromString(qt5FontDescription(description));
#else
            font->fromString(description);
#endif
        }
    }
    return &*font;
}

KdeGlobals::Look KdeGlobals::readLook() const
{
    Look look;
    look.palette = KColorScheme::createApplicationPalette(m_config);

    for (int role = 0; role < FontRoleCount; ++role) {
        const FontSetting &setting = FontSettings[role];
        look.fontDescriptions[role] = m_config->group(QLatin1String(setting.group)).readEntry(setting.key, QString());
    }

    const KConfigGroup kde = m_config->group(QStringLiteral("KDE"));
    auto &hints = look.hints;
    const int cursorBlinkRate = kde.readEntry("CursorBlinkRate", 1000);
    hints[QPlatformTheme::CursorFlashTime] = cursorBlinkRate > 0 ? qBound(200, cursorBlinkRate, 2000) : 0;
    hints[QPlatformTheme::MouseDoubleClickInterval] = kde.readEntry("DoubleClickInterval", 400);
    hints[QPlatformTheme::StartDragDistance] = kde.readEntry("StartDragDist", 10);
    hints[QPlatformTheme::StartDragTime] = kde.readEntry("StartDragTime", 500);
    hints[QPlatformTheme::WheelScrollLines] = kde.readEntry("WheelScrollLines", 3);
    hints[QPlatformTheme::ItemViewActivateItemOnSingleClick] = kde.readEntry("SingleClick", false);
    hints[QPlatformTheme::DialogButtonBoxButtonsHaveIcons] = kde.readEntry("ShowIconsOnPushButtons", true);
    look.showIconsInMenus = kde.readEntry("ShowIconsInMenuItems", true);
    hints[QPlatformTheme::UiEffects] =
        int(QPlatformTheme::HoverEffect) | (kde.readEntry("GraphicEffectsLevel", 0) != 0 ? int(QPlatformTheme::GeneralUiEffect) : 0);
    hints[QPlatformTheme::DialogButtonBoxLayout] = int(QPlatformDialogHelper::KdeLayout);
    hints[QPlatformTheme::KeyboardScheme] = int(QPlatformTheme::KdeKeyboardScheme);
    hints[QPlatformTheme::UseFullScreenForPopupMenu] = true;
    hints[QPlatformTheme::ShowShortcutsInContextMenus] = true;
    hints[QPlatformTheme::IconPixmapSizes] = QVariant::fromValue(QList<int>{512, 256, 128, 64, 32, 22, 16, 8});
    hints[QPlatformTheme::ToolButtonStyle] =
        int(toolButtonStyle(m_config->group(QStringLiteral("Toolbar style")).readEntry("ToolButtonStyle", QStringLiteral("TextBesideIcon"))));
    hints[QPlatformTheme::SystemIconThemeName] = m_config->group(QStringLiteral("Icons")).readEntry("Theme", QStringLiteral("breeze"));

    // The style kdeglobals names, then this project's, then Breeze and Qt's own.
    QStringList styleNames{QStringLiteral("Big"), QStringLiteral("breeze"), QStringLiteral("fusion"), QStringLiteral("windows")};
    const QString widgetStyle = kde.readEntry("widgetStyle", QString());
    if (!widgetStyle.isEmpty()) {
        styleNames.prepend(widgetStyle);
    }
    hints[QPlatformTheme::StyleNames] = styleNames;

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    hints[QPlatformTheme::ShowIconsInMenus] = look.showIconsInMenus;

    // Without an entry the pointer theme stays Qt's own choice, XCURSOR_THEME.
    const KConfig input(QStringLiteral("kcminputrc"), KConfig::NoGlobals);
    const KConfigGroup mouse = input.group(QStringLiteral("Mouse"));
    const QString cursorTheme = mouse.readEntry("cursorTheme", QString());
    if (!cursorTheme.isEmpty()) {
        hints[QPlatformTheme::MouseCursorTheme] = cursorTheme;
    }
    const int cursorSize = mouse.readEntry("cursorSize", 0);
    if (cursorSize > 0) {
        hints[QPlatformTheme::MouseCursorSize] = QSize(cursorSize, cursorSize);
    }
#endif
    return look;
}

}
