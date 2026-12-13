/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezebutton.h"
#include "breezedecoration.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/Private/DecoratedWindowPrivate>
#include <KDecoration3/Private/DecorationBridge>
#include <KDecoration3/Private/DecorationSettingsPrivate>

#include <KConfig>
#include <KConfigGroup>
#include <KPluginMetaData>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Big;
using KDecoration3::ColorGroup;
using KDecoration3::ColorRole;
using ButtonType = KDecoration3::DecorationButtonType;

namespace
{
constexpr qreal WindowWidth = 400;
constexpr qreal WindowHeight = 300;

//* The window KWin would decorate, in the state a test puts it in.
class TestWindow : public KDecoration3::DecoratedWindowPrivate
{
public:
    TestWindow(KDecoration3::DecoratedWindow *window, KDecoration3::Decoration *decoration)
        : DecoratedWindowPrivate(window, decoration)
    {
    }

    void setMaximized(bool horizontally, bool vertically)
    {
        m_maximizedHorizontally = horizontally;
        m_maximizedVertically = vertically;
        Q_EMIT window()->maximizedHorizontallyChanged(horizontally);
        Q_EMIT window()->maximizedVerticallyChanged(vertically);
        Q_EMIT window()->maximizedChanged(isMaximized());
    }

    void setAdjacentScreenEdges(Qt::Edges edges)
    {
        m_edges = edges;
        Q_EMIT window()->adjacentScreenEdgesChanged(edges);
    }

    void setActive(bool active)
    {
        m_active = active;
    }

    void setWindowColor(const QColor &color)
    {
        m_palette.setColor(QPalette::Window, color);
        Q_EMIT window()->paletteChanged(m_palette);
    }

    void announceIconChange()
    {
        Q_EMIT window()->iconChanged(icon());
    }

    bool isActive() const override
    {
        return m_active;
    }
    QString caption() const override
    {
        return QStringLiteral("Caption");
    }
    bool isOnAllDesktops() const override
    {
        return false;
    }
    bool isShaded() const override
    {
        return false;
    }
    QIcon icon() const override
    {
        return QIcon();
    }
    bool isMaximized() const override
    {
        return m_maximizedHorizontally && m_maximizedVertically;
    }
    bool isMaximizedHorizontally() const override
    {
        return m_maximizedHorizontally;
    }
    bool isMaximizedVertically() const override
    {
        return m_maximizedVertically;
    }
    bool isKeepAbove() const override
    {
        return false;
    }
    bool isKeepBelow() const override
    {
        return false;
    }
    bool isCloseable() const override
    {
        return true;
    }
    bool isMaximizeable() const override
    {
        return true;
    }
    bool isMinimizeable() const override
    {
        return true;
    }
    bool providesContextHelp() const override
    {
        return false;
    }
    bool isModal() const override
    {
        return false;
    }
    bool isShadeable() const override
    {
        return false;
    }
    bool isMoveable() const override
    {
        return true;
    }
    bool isResizeable() const override
    {
        return true;
    }
    qreal width() const override
    {
        return WindowWidth;
    }
    qreal height() const override
    {
        return WindowHeight;
    }
    QSizeF size() const override
    {
        return QSizeF(WindowWidth, WindowHeight);
    }
    QPalette palette() const override
    {
        return m_palette;
    }
    Qt::Edges adjacentScreenEdges() const override
    {
        return m_edges;
    }
    qreal scale() const override
    {
        return 1;
    }
    qreal nextScale() const override
    {
        return 1;
    }
    QColor color(ColorGroup group, ColorRole role) const override
    {
        Q_UNUSED(group)
        return role == ColorRole::TitleBar ? QColor(30, 30, 30) : QColor(Qt::white);
    }
    QString windowClass() const override
    {
        return QStringLiteral("decoration-test");
    }
    bool hasApplicationMenu() const override
    {
        return false;
    }
    bool isApplicationMenuActive() const override
    {
        return false;
    }

    void requestShowToolTip(const QString &) override
    {
    }
    void requestHideToolTip() override
    {
    }
    void requestClose() override
    {
    }
    void requestToggleMaximization(Qt::MouseButtons) override
    {
    }
    void requestMinimize() override
    {
    }
    void requestContextHelp() override
    {
    }
    void requestToggleOnAllDesktops() override
    {
    }
    void requestToggleShade() override
    {
    }
    void requestToggleKeepAbove() override
    {
    }
    void requestToggleKeepBelow() override
    {
    }
    void requestShowWindowMenu(const QRect &) override
    {
    }
    void showApplicationMenu(int) override
    {
    }
    void requestShowApplicationMenu(const QRect &, int) override
    {
    }

private:
    bool m_maximizedHorizontally = false;
    bool m_maximizedVertically = false;
    Qt::Edges m_edges;
    QPalette m_palette;
    bool m_active = true;
};

//* KWin's decoration settings: the title font and the button layout.
class TestSettings : public KDecoration3::DecorationSettingsPrivate
{
public:
    TestSettings(KDecoration3::DecorationSettings *settings, const QList<ButtonType> &leftButtons)
        : DecorationSettingsPrivate(settings)
        , m_leftButtons(leftButtons)
    {
        m_font.setPixelSize(12);
    }

    void setFont(const QFont &font)
    {
        m_font = font;
        Q_EMIT decorationSettings()->fontChanged(font);
    }

    bool isOnAllDesktopsAvailable() const override
    {
        return false;
    }
    void setAlphaChannelSupported(bool supported)
    {
        m_alphaChannelSupported = supported;
        Q_EMIT decorationSettings()->alphaChannelSupportedChanged(supported);
    }

    bool isAlphaChannelSupported() const override
    {
        return m_alphaChannelSupported;
    }
    bool isCloseOnDoubleClickOnMenu() const override
    {
        return false;
    }
    QList<ButtonType> decorationButtonsLeft() const override
    {
        return m_leftButtons;
    }
    QList<ButtonType> decorationButtonsRight() const override
    {
        return {ButtonType::Minimize, ButtonType::Maximize, ButtonType::Close};
    }
    KDecoration3::BorderSize borderSize() const override
    {
        return KDecoration3::BorderSize::None;
    }
    QFont font() const override
    {
        return m_font;
    }

private:
    QFont m_font;
    QList<ButtonType> m_leftButtons;
    bool m_alphaChannelSupported = true;
};

class TestBridge : public KDecoration3::DecorationBridge
{
public:
    explicit TestBridge(const QList<ButtonType> &leftButtons)
        : m_leftButtons(leftButtons)
    {
    }

    std::unique_ptr<KDecoration3::DecoratedWindowPrivate> createClient(KDecoration3::DecoratedWindow *client, KDecoration3::Decoration *decoration) override
    {
        auto window = std::make_unique<TestWindow>(client, decoration);
        lastWindow = window.get();
        return window;
    }

    std::unique_ptr<KDecoration3::DecorationSettingsPrivate> settings(KDecoration3::DecorationSettings *parent) override
    {
        auto settings = std::make_unique<TestSettings>(parent, m_leftButtons);
        lastSettings = settings.get();
        return settings;
    }

    TestWindow *lastWindow = nullptr;
    TestSettings *lastSettings = nullptr;

private:
    QList<ButtonType> m_leftButtons;
};

QList<qreal> corners(const KDecoration3::BorderRadius &radius)
{
    return {radius.topLeft(), radius.topRight(), radius.bottomRight(), radius.bottomLeft()};
}

//* A decoration set up as KWin sets one up, its next state applied at once.
struct Frame {
    explicit Frame(KDecoration3::Style style = KDecoration3::Style::Titled, const QList<ButtonType> &leftButtons = {})
        : bridge(leftButtons)
        , settings(std::make_shared<KDecoration3::DecorationSettings>(&bridge))
    {
        const QVariantMap arguments{{QStringLiteral("bridge"), QVariant::fromValue<KDecoration3::DecorationBridge *>(&bridge)},
                                    {QStringLiteral("style"), QVariant::fromValue(style)}};
        decoration = std::make_unique<Decoration>(nullptr, QVariantList{arguments});
        decoration->setSettings(settings);
        decoration->create();
        QObject::connect(decoration.get(),
                         &KDecoration3::Decoration::nextStateChanged,
                         decoration.get(),
                         [this](std::shared_ptr<KDecoration3::DecorationState> state) {
                             decoration->apply(state->clone());
                         });
        initialized = decoration->init();
    }

    TestWindow &window() const
    {
        return *bridge.lastWindow;
    }

    TestBridge bridge;
    std::shared_ptr<KDecoration3::DecorationSettings> settings;
    std::unique_ptr<Decoration> decoration;
    bool initialized = false;
};

QImage paintedFrame(const Frame &frame)
{
    QImage canvas(QSize(WindowWidth, WindowHeight), QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);
    frame.decoration->paint(&painter, canvas.rect());
    return canvas;
}

//* The bar's painted opacity, 0 to 255, left of the title.
int paintedBarAlpha(const Frame &frame)
{
    return paintedFrame(frame).pixelColor(100, 2).alpha();
}

const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString PortalInterface = QStringLiteral("org.freedesktop.portal.Settings");

//* Read by the tests' window-effects plugin, which then offers no blur.
constexpr char NoBlur[] = "BIG_QT_THEME_TEST_NO_BLUR";

void writeKwinBlurEnabled(bool enabled)
{
    KConfig kwin(QStringLiteral("kwinrc"), KConfig::SimpleConfig);
    KConfigGroup(&kwin, QStringLiteral("Plugins")).writeEntry("blurEnabled", enabled, KConfig::Notify);
    QVERIFY(kwin.sync());
}

//* The portal's contrast is a uint32, 1 for high contrast.
QDBusMessage contrastChange(uint contrast)
{
    QDBusMessage change = QDBusMessage::createSignal(PortalPath, PortalInterface, QStringLiteral("SettingChanged"));
    change << QStringLiteral("org.freedesktop.appearance") << QStringLiteral("contrast") << QVariant::fromValue(QDBusVariant(contrast));
    return change;
}
}

//* The settings portal on a connection of its own. It holds each read until
//* the test answers, as a portal waiting on KWin would.
class FakePortal : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Settings")

public:
    explicit FakePortal(const QDBusConnection &connection)
        : m_connection(connection)
    {
    }

    bool serve()
    {
        return m_connection.registerObject(PortalPath, this, QDBusConnection::ExportScriptableSlots) && m_connection.registerService(PortalService);
    }

    void answer(uint contrast)
    {
        for (const QDBusMessage &read : std::as_const(m_pending)) {
            m_connection.send(read.createReply(QVariant::fromValue(QDBusVariant(contrast))));
        }
        m_pending.clear();
    }

    void announce(uint contrast)
    {
        m_connection.send(contrastChange(contrast));
    }

    QStringList requests;

public Q_SLOTS:
    Q_SCRIPTABLE QDBusVariant ReadOne(const QString &group, const QString &key, const QDBusMessage &message)
    {
        message.setDelayedReply(true);
        requests.append(group + QLatin1Char(' ') + key);
        m_pending.append(message);
        return {};
    }

private:
    QDBusConnection m_connection;
    QList<QDBusMessage> m_pending;
};

//* Counts the contrast changes the bus delivers, from any sender.
class SignalWitness : public QObject
{
    Q_OBJECT

public:
    int heard = 0;

public Q_SLOTS:
    void hear()
    {
        ++heard;
    }
};

class DecorationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // Neither the desktop's big-qt-themerc nor its kdeglobals may reach the frame.
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        qputenv("XDG_CONFIG_DIRS", m_config.path().toLocal8Bit());

        // A translucent bar, for high contrast to turn opaque.
        KConfig theme(QStringLiteral("big-qt-themerc"), KConfig::SimpleConfig);
        KConfigGroup(&theme, QStringLiteral("TitleBarOpacity")).writeEntry("TitleBarOpacityActive", 60);
        QVERIFY(theme.sync());

        // Served before the first frame reads it.
        m_portal = std::make_unique<FakePortal>(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("fake-portal")));
        QVERIFY(m_portal->serve());
    }

    void topEdgeResizesUnlessMaximizedVertically()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        const qreal reach = frame.decoration->resizeOnlyBorderBottom();
        QVERIFY(reach > 0);
        QCOMPARE(frame.decoration->resizeOnlyBorderTop(), reach);

        frame.window().setMaximized(false, true);
        QCOMPARE(frame.decoration->resizeOnlyBorderTop(), 0.0);

        frame.window().setMaximized(true, false);
        QCOMPARE(frame.decoration->resizeOnlyBorderTop(), reach);
    }

    void titleBarMeetsTheWindowWithoutALine()
    {
        // libadwaita's header bar draws no line above the content.
        Frame frame;
        QVERIFY(frame.initialized);
        frame.window().setWindowColor(Qt::white);
        const int foot = int(frame.decoration->borderTop()) - 1;
        const QImage image = paintedFrame(frame);
        QCOMPARE(image.pixelColor(100, foot), image.pixelColor(100, foot - 2));
    }

    void tiledWindowSquaresEveryCorner_data()
    {
        QTest::addColumn<Qt::Edges>("edges");
        QTest::newRow("left") << Qt::Edges(Qt::LeftEdge);
        QTest::newRow("right") << Qt::Edges(Qt::RightEdge);
        QTest::newRow("top") << Qt::Edges(Qt::TopEdge);
        QTest::newRow("bottom") << Qt::Edges(Qt::BottomEdge);
        QTest::newRow("left half") << (Qt::LeftEdge | Qt::TopEdge | Qt::BottomEdge);
    }

    void tiledWindowSquaresEveryCorner()
    {
        QFETCH(Qt::Edges, edges);
        Frame frame;
        QVERIFY(frame.initialized);
        const QPointF topLeft(0.5, 0.5);
        const QPointF topRight(WindowWidth - 0.5, 0.5);

        // WindowCornerRadius defaults to libadwaita's 15 in breezesettingsdata.kcfg.
        QCOMPARE(corners(frame.decoration->borderRadius()), QList<qreal>({15, 15, 15, 15}));
        QVERIFY(!frame.decoration->barShape().contains(topLeft));

        frame.window().setAdjacentScreenEdges(edges);
        QCOMPARE(corners(frame.decoration->borderRadius()), QList<qreal>({0, 0, 0, 0}));
        QVERIFY(frame.decoration->barShape().contains(topLeft));
        QVERIFY(frame.decoration->barShape().contains(topRight));
    }

    void buttonsFollowTallerBar()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        const qreal before = frame.decoration->barHeight();

        QFont large;
        large.setPixelSize(40);
        frame.bridge.lastSettings->setFont(large);
        const qreal bar = frame.decoration->barHeight();
        QVERIFY2(bar > before, qPrintable(QStringLiteral("bar %1 after %2").arg(bar).arg(before)));
        QCOMPARE(frame.decoration->borderTop(), bar);

        const QList<Button *> buttons = frame.decoration->findChildren<Button *>();
        QCOMPARE(buttons.size(), 3);
        for (const Button *button : buttons) {
            QCOMPARE(button->geometry().top(), 0.0);
            QCOMPARE(button->geometry().height(), bar);
        }
    }

    void outerButtonsReachScreenEdges()
    {
        Frame frame(KDecoration3::Style::Titled, {ButtonType::Menu});
        QVERIFY(frame.initialized);
        Button *menu = nullptr;
        Button *close = nullptr;
        for (Button *button : frame.decoration->findChildren<Button *>()) {
            if (button->type() == ButtonType::Menu) {
                menu = button;
            } else if (button->type() == ButtonType::Close) {
                close = button;
            }
        }
        QVERIFY(menu && close);
        const auto paintedButton = [](Button *button) {
            QImage canvas(QSize(WindowWidth, WindowHeight), QImage::Format_ARGB32_Premultiplied);
            canvas.fill(Qt::transparent);
            QPainter painter(&canvas);
            button->paint(&painter, canvas.rect());
            return canvas;
        };
        // A floating window keeps GTK's 7 pixels at the bar's ends.
        QCOMPARE(menu->geometry().left(), 7.0);
        QCOMPARE(close->geometry().right(), WindowWidth - 7);

        // Spanning the screen, the bar's 5 pixels go to the outer buttons, so
        // a pointer pushed into the corner lands on them; the circle stays.
        frame.window().setMaximized(true, true);
        QCOMPARE(menu->geometry().left(), 0.0);
        QCOMPARE(close->geometry().right(), WindowWidth);
        QVERIFY(close->contains(QPointF(WindowWidth - 0.5, 0.5)));
        const QImage closeMaximized = paintedButton(close);
        for (int x = WindowWidth - 5; x < WindowWidth; ++x) {
            for (int y = 0; y < closeMaximized.height(); ++y) {
                QCOMPARE(closeMaximized.pixelColor(x, y).alpha(), 0);
            }
        }

        frame.window().setMaximized(false, false);
        QCOMPARE(close->geometry().right(), WindowWidth - 7);
        frame.window().setAdjacentScreenEdges(Qt::RightEdge);
        QCOMPARE(menu->geometry().left(), 7.0);
        QCOMPARE(close->geometry().right(), WindowWidth);
    }

    void outerButtonsReachScreenEdgesRightToLeft()
    {
        // Right to left the groups swap sides and lay out from their right
        // end: Close is the leftmost button, the window menu the rightmost.
        QGuiApplication::setLayoutDirection(Qt::RightToLeft);
        auto restore = qScopeGuard([] {
            QGuiApplication::setLayoutDirection(Qt::LeftToRight);
        });
        Frame frame(KDecoration3::Style::Titled, {ButtonType::Menu});
        QVERIFY(frame.initialized);
        Button *menu = nullptr;
        Button *close = nullptr;
        for (Button *button : frame.decoration->findChildren<Button *>()) {
            if (button->type() == ButtonType::Menu) {
                menu = button;
            } else if (button->type() == ButtonType::Close) {
                close = button;
            }
        }
        QVERIFY(menu && close);
        QCOMPARE(close->geometry().left(), 7.0);
        QCOMPARE(menu->geometry().right(), WindowWidth - 7);

        frame.window().setMaximized(true, true);
        QCOMPARE(close->geometry().left(), 0.0);
        QCOMPARE(menu->geometry().right(), WindowWidth);
        QVERIFY(close->contains(QPointF(0.5, 0.5)));
        // Close takes the reach, so its circle stays 10 pixels in from the
        // screen's edge, the bar's 5 and its own 5.
        QImage canvas(QSize(WindowWidth, WindowHeight), QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        close->paint(&painter, canvas.rect());
        painter.end();
        for (int x = 0; x < 10; ++x) {
            for (int y = 0; y < int(frame.decoration->borderTop()); ++y) {
                QCOMPARE(canvas.pixelColor(x, y).alpha(), 0);
            }
        }
    }

    void hiddenOuterButtonHandsCornerOn()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        Button *maximize = nullptr;
        Button *close = nullptr;
        for (Button *button : frame.decoration->findChildren<Button *>()) {
            if (button->type() == ButtonType::Maximize) {
                maximize = button;
            } else if (button->type() == ButtonType::Close) {
                close = button;
            }
        }
        QVERIFY(maximize && close);
        close->setVisible(false);
        frame.window().setMaximized(true, true);
        QCOMPARE(maximize->geometry().right(), WindowWidth);
        QVERIFY(maximize->contains(QPointF(WindowWidth - 0.5, 0.5)));
    }

    void barTightensWhenSpanningScreenHeight()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        const qreal floating = frame.decoration->barHeight();
        frame.window().setMaximized(true, true);
        const qreal maximized = frame.decoration->barHeight();
        QCOMPARE(frame.decoration->borderTop(), maximized);
        QVERIFY2(maximized < floating, qPrintable(QStringLiteral("maximized %1, floating %2").arg(maximized).arg(floating)));
        frame.window().setMaximized(false, false);
        frame.window().setAdjacentScreenEdges(Qt::TopEdge | Qt::BottomEdge | Qt::LeftEdge);
        QCOMPARE(frame.decoration->barHeight(), maximized);
        frame.window().setAdjacentScreenEdges({});
        QCOMPARE(frame.decoration->barHeight(), floating);
    }

    void floatingWindowWearsOutline()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        // libadwaita: a light window has the shadow's one pixel ring alone.
        QVERIFY(frame.decoration->borderOutline().isNull());
        const QList<FrameShadowLayer> layers = frameShadowLayers(*frame.decoration->internalSettings(), true);
        QCOMPARE(layers.last().radius, 0);
        QCOMPARE(layers.last().spread, 1);

        // A dark one a rim of 7 % white over the window's colour.
        frame.window().setWindowColor(QColor(34, 34, 38));
        const KDecoration3::BorderOutline outline = frame.decoration->borderOutline();
        QCOMPARE(outline.thickness(), 1.0);
        QCOMPARE(outline.color().rgb(), QColor(49, 49, 53).rgb());
        frame.window().setMaximized(true, true);
        QVERIFY(frame.decoration->borderOutline().isNull());
    }

    void animationFactorFollowsKdeglobals()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        // 150 ms times AnimationDurationFactor, which kdeglobals leaves at 1.
        QCOMPARE(frame.decoration->animationsDuration(), 150.0);

        // Written as System Settings writes it, with no KWin reconfigure after.
        KConfig globals(QStringLiteral("kdeglobals"), KConfig::SimpleConfig);
        KConfigGroup(&globals, QStringLiteral("KDE")).writeEntry("AnimationDurationFactor", 0.5, KConfig::Notify);
        QVERIFY(globals.sync());
        QTRY_COMPARE(frame.decoration->animationsDuration(), 75.0);
    }

    void shadowStyleDrawsOnlyShadow()
    {
        Frame frame(KDecoration3::Style::Shadow);
        QVERIFY(frame.initialized);
        QCOMPARE(frame.decoration->borders(), QMarginsF());
        QVERIFY(frame.decoration->findChildren<Button *>().isEmpty());
        QVERIFY(frame.decoration->shadow());

        QImage blank(QSize(WindowWidth, WindowHeight), QImage::Format_ARGB32_Premultiplied);
        blank.fill(Qt::transparent);
        QCOMPARE(paintedFrame(frame), blank);

        frame.window().setMaximized(true, true);
        QCOMPARE(frame.decoration->borders(), QMarginsF());

        // KWin asks for the style only from a plugin whose metadata lists it.
        const KPluginMetaData metadata(QStringLiteral(DECORATION_PLUGIN));
        QVERIFY2(metadata.isValid(), DECORATION_PLUGIN);
        const QJsonArray styles = metadata.rawData().value(QStringLiteral("org.kde.kdecoration3")).toObject().value(QStringLiteral("styles")).toArray();
        QVERIFY(styles.contains(QStringLiteral("shadow")));
        QVERIFY(styles.contains(QStringLiteral("titled")));
    }

    void portalHighContrastDrawsOpaqueBar()
    {
        Frame first;
        Frame second;
        QVERIFY(first.initialized && second.initialized);
        // One read of each setting for every frame, and no frame waits for its answer.
        QTRY_COMPARE(m_portal->requests,
                     QStringList({QStringLiteral("org.freedesktop.appearance contrast"), QStringLiteral("org.freedesktop.appearance reduced-motion")}));
        // TitleBarOpacityActive 60 is 60 * 255 / 100.
        QCOMPARE(paintedBarAlpha(first), 153);
        QVERIFY(!first.decoration->blurRegion().isEmpty());

        m_portal->answer(1);
        QTRY_COMPARE(paintedBarAlpha(first), 255);
        QCOMPARE(paintedBarAlpha(second), 255);
        QVERIFY(first.decoration->blurRegion().isEmpty());

        // Only the portal speaks for the setting.
        SignalWitness witness;
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.connect(QString(), PortalPath, PortalInterface, QStringLiteral("SettingChanged"), &witness, SLOT(hear())));
        QVERIFY(bus.send(contrastChange(0)));
        QTRY_COMPARE(witness.heard, 1);
        QCOMPARE(paintedBarAlpha(first), 255);

        m_portal->announce(0);
        QTRY_COMPARE(witness.heard, 2);
        QCOMPARE(paintedBarAlpha(first), 153);
        QCOMPARE(paintedBarAlpha(second), 153);
    }

    void blurUnavailableDrawsOpaqueBar()
    {
        Frame frame;
        QVERIFY(frame.initialized);
        QCOMPARE(paintedBarAlpha(frame), 153);
        QVERIFY(!frame.decoration->blurRegion().isEmpty());

        // KWin rewrites [Plugins] as the blur effect is turned off and unloads it.
        qputenv(NoBlur, "1");
        writeKwinBlurEnabled(false);
        QTRY_COMPARE(paintedBarAlpha(frame), 255);
        QVERIFY(frame.decoration->blurRegion().isEmpty());

        Frame later;
        QVERIFY(later.initialized);
        QCOMPARE(paintedBarAlpha(later), 255);

        qunsetenv(NoBlur);
        writeKwinBlurEnabled(true);
        QTRY_COMPARE(paintedBarAlpha(frame), 153);
        QVERIFY(!frame.decoration->blurRegion().isEmpty());
    }

    void opaqueBarWithSquareCornersIsOpaque()
    {
        // Without blur the bar is opaque, and only rounded corners show the desktop.
        qputenv(NoBlur, "1");
        const auto blurBack = qScopeGuard([] {
            qunsetenv(NoBlur);
        });
        Frame frame;
        QVERIFY(frame.initialized);
        QVERIFY(!frame.decoration->isOpaque());

        frame.window().setAdjacentScreenEdges(Qt::LeftEdge | Qt::TopEdge | Qt::BottomEdge);
        QVERIFY(frame.decoration->isOpaque());

        frame.window().setAdjacentScreenEdges({});
        QVERIFY(!frame.decoration->isOpaque());

        frame.bridge.lastSettings->setAlphaChannelSupported(false);
        QVERIFY(frame.decoration->isOpaque());
    }

    void iconChangeRepaintsOnlyMenuButton()
    {
        Frame frame(KDecoration3::Style::Titled, {ButtonType::Menu});
        QVERIFY(frame.initialized);
        const QList<Button *> buttons = frame.decoration->findChildren<Button *>();
        const auto menu = std::find_if(buttons.begin(), buttons.end(), [](const Button *button) {
            return button->type() == ButtonType::Menu;
        });
        QVERIFY(menu != buttons.end());

        QSignalSpy damage(frame.decoration.get(), &KDecoration3::Decoration::damaged);
        frame.window().announceIconChange();
        QCOMPARE(damage.size(), 1);
        QCOMPARE(damage.first().first().value<QRegion>(), QRegion((*menu)->geometry().toAlignedRect()));
    }

private:
    QTemporaryDir m_config;
    std::unique_ptr<FakePortal> m_portal;
};

QTEST_MAIN(DecorationTest)

#include "decorationtest.moc"
