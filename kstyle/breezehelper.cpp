/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2021-2025 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezehelper.h"

#if KLASSY_STYLE_DEBUG_MODE
#include "setqdebug_logging.h"
#endif

#include "breeze.h"
#include "breezedecorationsettingsprovider.h"
#include "breezepropertynames.h"
#include "breezestyleconfigdata.h"
#include "renderdecorationbuttonicon.h"
#include "systemicontheme.h"

#include <KColorScheme>
#include <KColorUtils>
#include <KIconColors>
#include <KIconLoader>
#include <KWindowSystem>
#if __has_include(<KX11Extras>)
#include <KX11Extras>
#endif

#include <algorithm>
#include <memory>

#include <QApplication>
#include <QDialog>
#include <QDockWidget>
#include <QFileInfo>
#include <QMainWindow>
#include <QMdiArea>
#include <QMenuBar>
#include <QPainter>
#include <QStyleOption>
#include <QTreeView>
#include <QWindow>

namespace Klassy
{

//* contrast for arrow and treeline rendering
static const qreal arrowShade = 0.15;

static const qreal highlightBackgroundAlpha = Metrics::Blend_Value;

static const auto radioCheckSunkenDarkeningFactor = 110;

//____________________________________________________________________
Helper::Helper(KSharedConfig::Ptr config)
    : QObject()
    , _config(std::move(config))
    , _kwinConfig(KSharedConfig::openConfig("kwinrc"))
    , _decorationConfig(DecorationSettingsProvider::self()->internalSettings())
{
#if KLASSY_STYLE_DEBUG_MODE
    setDebugOutput(KLASSY_QDEBUG_OUTPUT_PATH_RELATIVE_HOME);
#endif
}

//____________________________________________________________________
KSharedConfig::Ptr Helper::config() const
{
    return _config;
}

//____________________________________________________________________
QSharedPointer<InternalSettings> Helper::decorationConfig() const
{
    return _decorationConfig;
}

KSharedConfigPtr Helper::colorSchemeConfig() const
{
    return _colorSchemeConfig;
}

//____________________________________________________________________
void Helper::loadConfig()
{
    // Take a copy of the configuration flags the metrics header exposes, so
    // nothing on a paint or event path has to reach the config singleton.
    AdwaitaMetrics::refreshConfigurationCache();

    _viewFocusBrush = KStatefulBrush(KColorScheme::View, KColorScheme::FocusColor);
    _viewHoverBrush = KStatefulBrush(KColorScheme::View, KColorScheme::HoverColor);
    _buttonFocusBrush = KStatefulBrush(KColorScheme::Button, KColorScheme::FocusColor);
    _buttonHoverBrush = KStatefulBrush(KColorScheme::Button, KColorScheme::HoverColor);
    _windowNegativeTextBrush = KStatefulBrush(KColorScheme::Window, KColorScheme::NegativeText);
    _viewNegativeTextBrush = KStatefulBrush(KColorScheme::View, KColorScheme::NegativeText);
    _viewNeutralTextBrush = KStatefulBrush(KColorScheme::View, KColorScheme::NeutralText);

    _config->reparseConfiguration();
    _kwinConfig->reparseConfiguration();
    _cachedAutoValid = false;
    DecorationSettingsProvider::self()->reconfigure();
    _decorationConfig = DecorationSettingsProvider::self()->internalSettings();

    const QString colorSchemePath = qApp->property("KDE_COLOR_SCHEME_PATH").toString();
    if (colorSchemePath.isEmpty() || colorSchemePath == QStringLiteral("kdeglobals")) {
        _colorSchemeConfig = KSharedConfig::openConfig();
    } else {
        _colorSchemeConfig = KSharedConfig::openConfig(colorSchemePath, KConfig::SimpleConfig);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    _contrastBias = KColorScheme::frameContrast();
#else
    _contrastBias = 0.2;
#endif

    // bool isApplicationSpecificColorScheme = (!colorSchemePath.isEmpty() && colorSchemePath != QStringLiteral("kdeglobals"));

    // bool noCache = _decorationConfig->property("noCacheException").toBool() || isApplicationSpecificColorScheme;
    bool noCache = true; // cannot easily cache between applications. TODO: reimplement with shared memory and re-enable

    if (noCache) {
        if (!_decorationColors || _decorationColors->isCachedPalette()) {
            _decorationColors = std::make_unique<DecorationColors>(false, true);
        }
    } else {
        if (!_decorationColors || !_decorationColors->isCachedPalette()) {
            _decorationColors = std::make_unique<DecorationColors>(true, true);
        }
    }

    bool generateColors = false;
    QPalette palette(QApplication::palette());

    if (!_decorationColors->areColorsGenerated()) {
        generateColors = true;
    } else {
        if (!_generateDecorationColorsOnDecorationColorSettingsUpdateUuid.isEmpty()
            && (noCache
                || (!noCache
                    && _generateDecorationColorsOnDecorationColorSettingsUpdateUuid
                        != _decorationColors->settingsUpdateUuid()))) { // case from generateDecorationColorsOnDecorationSettingsPaletteUpdate()
            generateColors = true;
        }
        // TODO: palette may not be a reliable indicator of the entire colour scheme - get an update to KDecoration3::DecoratedWindow to read QString
        // m_colorScheme instead and update to compare m_colorScheme and system titlebar colours
        if (!generateColors && palette != *_decorationColors->basePalette()) {
            generateColors = true;
        }
    }

    if (generateColors) {
        DecorationColors::readSystemTitleBarColors(_config,
                                                   _systemActiveTitleBarColor,
                                                   _systemInactiveTitleBarColor,
                                                   _systemActiveTitleBarTextColor,
                                                   _systemInactiveTitleBarTextColor,
                                                   colorSchemePath);

        bool colorSchemeHasHeaderColor = KColorScheme::isColorSetSupported(_colorSchemeConfig, KColorScheme::Header);
        if (_decorationConfig->matchTitleBarToApplicationColor() && !colorSchemeHasHeaderColor) {
            _systemActiveTitleBarColor = palette.color(QPalette::ColorGroup::Active, QPalette::ColorRole::Window);
            _systemInactiveTitleBarColor = palette.color(QPalette::ColorGroup::Inactive, QPalette::ColorRole::Window);
            _systemActiveTitleBarTextColor = palette.color(QPalette::ColorGroup::Active, QPalette::ColorRole::WindowText);
            _systemInactiveTitleBarTextColor = palette.color(QPalette::ColorGroup::Inactive, QPalette::ColorRole::WindowText);
        }

        _decorationColors->generateDecorationColors(palette,
                                                    _decorationConfig,
                                                    _systemActiveTitleBarTextColor,
                                                    _systemActiveTitleBarColor,
                                                    _systemInactiveTitleBarTextColor,
                                                    _systemInactiveTitleBarColor,
                                                    _generateDecorationColorsOnDecorationColorSettingsUpdateUuid);
        _generateDecorationColorsOnDecorationColorSettingsUpdateUuid = "";
    }

    if (AdwaitaMetrics::isAdwaitaMode()) {
        Metrics::Frame_FrameRadius = AdwaitaMetrics::frameRadius();
        Metrics::CheckBox_Radius = AdwaitaMetrics::checkBoxRadius();
    } else {
        Metrics::Frame_FrameRadius =
            StyleConfigData::frameCornerRadius() ? StyleConfigData::frameCustomCornerRadius() : qMin(5.0, _decorationConfig->windowCornerRadius());
        Metrics::CheckBox_Radius = qMax(0.0, Metrics::Frame_FrameRadius - 1);
    }
}

QColor transparentize(const QColor &color, qreal amount)
{
    auto clone = color;
    clone.setAlphaF(amount);
    return clone;
}

//____________________________________________________________________
QColor Helper::frameOutlineColor(const QPalette &palette, bool mouseOver, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor outline(KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), frameIntensityBias()));

    // focus takes precedence over hover
    if (mode == AnimationFocus) {
        const QColor focus(focusColor(palette));
        const QColor hover(hoverColor(palette));

        if (mouseOver) {
            outline = KColorUtils::mix(hover, focus, opacity);
        } else {
            outline = KColorUtils::mix(outline, focus, opacity);
        }

    } else if (hasFocus) {
        outline = focusColor(palette);

    } else if (mode == AnimationHover) {
        const QColor hover(hoverColor(palette));
        outline = KColorUtils::mix(outline, hover, opacity);

    } else if (mouseOver) {
        outline = hoverColor(palette);
    }

    return outline;
}

//____________________________________________________________________
QColor Helper::focusOutlineColor(const QPalette &palette) const
{
    return KColorUtils::mix(focusColor(palette), palette.color(QPalette::WindowText), 0.15);
}

//____________________________________________________________________
QColor Helper::hoverOutlineColor(const QPalette &palette) const
{
    return KColorUtils::mix(hoverColor(palette), palette.color(QPalette::WindowText), 0.15);
}

//____________________________________________________________________
QColor Helper::buttonFocusOutlineColor(const QPalette &palette) const
{
    return KColorUtils::mix(buttonFocusColor(palette), palette.color(QPalette::ButtonText), 0.15);
}

//____________________________________________________________________
QColor Helper::buttonHoverOutlineColor(const QPalette &palette) const
{
    return KColorUtils::mix(buttonHoverColor(palette), palette.color(QPalette::ButtonText), 0.15);
}

//____________________________________________________________________
QColor Helper::sidePanelOutlineColor(const QPalette &palette, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor outline(palette.color(QPalette::Inactive, QPalette::Highlight));
    const QColor &focus = palette.color(QPalette::Active, QPalette::Highlight);

    if (mode == AnimationFocus) {
        outline = KColorUtils::mix(outline, focus, opacity);

    } else if (hasFocus) {
        outline = focus;
    }

    return outline;
}

//____________________________________________________________________
QColor Helper::frameBackgroundColor(const QPalette &palette, QPalette::ColorGroup group) const
{
    return KColorUtils::mix(palette.color(group, QPalette::Window), palette.color(group, QPalette::Base), Metrics::Blend_Value);
}

//____________________________________________________________________
QColor Helper::arrowColor(const QPalette &palette, QPalette::ColorGroup group, QPalette::ColorRole role) const
{
    switch (role) {
    case QPalette::Text:
        return KColorUtils::mix(palette.color(group, QPalette::Text), palette.color(group, QPalette::Base), arrowShade);
    case QPalette::WindowText:
        return KColorUtils::mix(palette.color(group, QPalette::WindowText), palette.color(group, QPalette::Window), arrowShade);
    case QPalette::ButtonText:
        return KColorUtils::mix(palette.color(group, QPalette::ButtonText), palette.color(group, QPalette::Button), arrowShade);
    default:
        return palette.color(group, role);
    }
}

//____________________________________________________________________
QColor Helper::arrowColor(const QPalette &palette, bool mouseOver, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor outline(arrowColor(palette, QPalette::WindowText));
    if (mode == AnimationHover) {
        const QColor focus(focusColor(palette));
        const QColor hover(hoverColor(palette));
        if (hasFocus) {
            outline = KColorUtils::mix(focus, hover, opacity);
        } else {
            outline = KColorUtils::mix(outline, hover, opacity);
        }

    } else if (mouseOver) {
        outline = hoverColor(palette);

    } else if (mode == AnimationFocus) {
        const QColor focus(focusColor(palette));
        outline = KColorUtils::mix(outline, focus, opacity);

    } else if (hasFocus) {
        outline = focusColor(palette);
    }

    return outline;
}

//____________________________________________________________________
QColor Helper::sliderOutlineColor(const QPalette &palette, bool mouseOver, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor outline(KColorUtils::mix(palette.color(QPalette::Button), palette.color(QPalette::ButtonText), frameIntensityBias()));

    // hover takes precedence over focus
    if (mode == AnimationHover) {
        const QColor hover(hoverColor(palette));
        const QColor focus(focusColor(palette));
        if (hasFocus) {
            outline = KColorUtils::mix(focus, hover, opacity);
        } else {
            outline = KColorUtils::mix(outline, hover, opacity);
        }

    } else if (mouseOver) {
        outline = hoverColor(palette);

    } else if (mode == AnimationFocus) {
        const QColor focus(focusColor(palette));
        outline = KColorUtils::mix(outline, focus, opacity);

    } else if (hasFocus) {
        outline = focusColor(palette);
    }

    return outline;
}

//____________________________________________________________________
QColor Helper::scrollBarHandleColor(const QPalette &palette, bool mouseOver, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor color(alphaColor(palette.color(QPalette::WindowText), 0.5));

    // hover takes precedence over focus
    if (mode == AnimationHover) {
        const QColor hover(hoverColor(palette));
        const QColor focus(focusColor(palette));
        if (hasFocus) {
            color = KColorUtils::mix(focus, hover, opacity);
        } else {
            color = KColorUtils::mix(color, hover, opacity);
        }

    } else if (mouseOver) {
        color = hoverColor(palette);

    } else if (mode == AnimationFocus) {
        const QColor focus(focusColor(palette));
        color = KColorUtils::mix(color, focus, opacity);

    } else if (hasFocus) {
        color = focusColor(palette);
    }

    return color;
}

//______________________________________________________________________________
QColor Helper::checkBoxIndicatorColor(const QPalette &palette, bool mouseOver, bool active, qreal opacity, AnimationMode mode) const
{
    QColor color(KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), 0.6));
    if (mode == AnimationHover) {
        const QColor focus(focusColor(palette));
        const QColor hover(hoverColor(palette));
        if (active) {
            color = KColorUtils::mix(focus, hover, opacity);
        } else {
            color = KColorUtils::mix(color, hover, opacity);
        }

    } else if (mouseOver) {
        color = hoverColor(palette);

    } else if (active) {
        color = focusColor(palette);
    }

    return color;
}

//______________________________________________________________________________
QColor Helper::separatorColor(const QPalette &palette) const
{
    if (AdwaitaMetrics::isAdwaitaMode()) {
        const qreal opacity = palette.color(QPalette::Window).lightnessF() < 0.5 ? 0.36 : 0.07;
        return shadowColor(palette, opacity);
    }

    return KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), frameIntensityBias());
}

//______________________________________________________________________________
QPalette Helper::disabledPalette(const QPalette &source, qreal ratio) const
{
    QPalette copy(source);

    const QList<QPalette::ColorRole> roles =
        {QPalette::Window, QPalette::Highlight, QPalette::WindowText, QPalette::ButtonText, QPalette::Text, QPalette::Button};
    for (const QPalette::ColorRole &role : roles) {
        copy.setColor(role, KColorUtils::mix(source.color(QPalette::Active, role), source.color(QPalette::Disabled, role), 1.0 - ratio));
    }

    return copy;
}

//____________________________________________________________________
QColor Helper::alphaColor(QColor color, qreal alpha) const
{
    if (alpha >= 0 && alpha < 1.0) {
        color.setAlphaF(alpha * color.alphaF());
    }
    return color;
}

//______________________________________________________________________________
void Helper::renderDebugFrame(QPainter *painter, const QRectF &rect) const
{
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(Qt::red);
    painter->drawRect(strokedRect(rect));
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderFocusRect(QPainter *painter, const QRectF &rect, const QBrush &brush, const QColor &outline, Sides sides, qreal radiusOverride) const
{
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);
    painter->setBrush(brush);

    if (!(outline.isValid() && sides)) {
        painter->setPen(Qt::NoPen);
        if (AdwaitaMetrics::isAdwaitaMode()) {
            const qreal radius = radiusOverride >= 0 ? radiusOverride : AdwaitaMetrics::selectionRadius();
            painter->drawRoundedRect(rect, radius, radius);
        } else {
            painter->drawRect(rect);
        }

    } else {
        painter->setClipRect(rect);

        QRectF copy(strokedRect(rect));

        const qreal radius(radiusOverride >= 0 ? radiusOverride : frameRadius(PenWidth::Frame));
        if (!(sides & SideTop)) {
            copy.adjust(0, -radius, 0, 0);
        }
        if (!(sides & SideBottom)) {
            copy.adjust(0, 0, 0, radius);
        }
        if (!(sides & SideLeft)) {
            copy.adjust(-radius, 0, 0, 0);
        }
        if (!(sides & SideRight)) {
            copy.adjust(0, 0, radius, 0);
        }

        painter->setPen(outline);
        // painter->setBrush( Qt::NoBrush );
        painter->drawRoundedRect(copy, radius, radius);
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderFocusLine(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    if (!color.isValid()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(color);

    painter->translate(0, 2);
    painter->drawLine(rect.bottomLeft(), rect.bottomRight());
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderFrameWithSides(QPainter *painter, const QRectF &rect, const QColor &color, Qt::Edges edges, const QColor &outline) const
{
    painter->save();

    painter->setRenderHint(QPainter::Antialiasing);

    QRectF frameRect(rect);

    // set brush
    painter->setBrush(color);
    painter->setPen(Qt::NoPen);

    // render
    painter->drawRect(frameRect);

    // set brush again
    painter->setBrush(Qt::NoBrush);
    painter->setPen(outline);

    // manually apply the effects of StrokedRect here but only to the edges with a frame
    if (edges & Qt::LeftEdge) {
        frameRect.adjust(0.5, 0.0, 0.0, 0.0);
    }
    if (edges & Qt::RightEdge) {
        frameRect.adjust(0.0, 0, -0.5, 0.0);
    }
    if (edges & Qt::TopEdge) {
        frameRect.adjust(0.0, 0.5, 0.0, 0.0);
    }
    if (edges & Qt::BottomEdge) {
        frameRect.adjust(0.0, 0.0, 0.0, -0.5);
    }

    // draw lines
    if (edges & Qt::LeftEdge) {
        painter->drawLine(QLineF(frameRect.topLeft(), frameRect.bottomLeft()));
    }
    if (edges & Qt::RightEdge) {
        painter->drawLine(QLineF(frameRect.topRight(), frameRect.bottomRight()));
    }
    if (edges & Qt::TopEdge) {
        painter->drawLine(QLineF(frameRect.topLeft(), frameRect.topRight()));
    }
    if (edges & Qt::BottomEdge) {
        painter->drawLine(QLineF(frameRect.bottomLeft(), frameRect.bottomRight()));
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderFrame(QPainter *painter, const QRectF &rect, const QColor &color, const QColor &outline, qreal radius) const
{
    painter->setRenderHint(QPainter::Antialiasing);

    QRectF frameRect(rect);
    if (radius < 0) {
        radius = frameRadius(PenWidth::NoPen);
    }

    // set pen
    if (outline.isValid()) {
        painter->setPen(outline);
        frameRect = strokedRect(frameRect);
        radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

    } else {
        painter->setPen(Qt::NoPen);
    }

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // render
    painter->drawRoundedRect(frameRect, radius, radius);
}

//______________________________________________________________________________
void Helper::renderSidePanelFrame(QPainter *painter, const QRectF &rect, const QColor &outline, Side side) const
{
    // check color
    if (!outline.isValid()) {
        return;
    }

    // adjust rect
    QRectF frameRect(strokedRect(rect));

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(outline);

    // render
    switch (side) {
    default:
    case SideLeft:
        painter->drawLine(frameRect.topRight(), frameRect.bottomRight());
        break;

    case SideTop:
        painter->drawLine(frameRect.topLeft(), frameRect.topRight());
        break;

    case SideRight:
        painter->drawLine(frameRect.topLeft(), frameRect.bottomLeft());
        break;

    case SideBottom:
        painter->drawLine(frameRect.bottomLeft(), frameRect.bottomRight());
        break;

    case AllSides: {
        const qreal radius(frameRadius(PenWidth::Frame));
        painter->drawRoundedRect(frameRect, radius, radius);
        break;
    }
    }
}

//______________________________________________________________________________
void Helper::renderMenuFrame(QPainter *painter,
                             const QRectF &rect,
                             const QColor &color,
                             const QColor &outline,
                             bool roundCorners,
                             Qt::Edges seamlessEdges,
                             qreal radiusOverride) const
{
    painter->save();

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // We simulate being able to independently adjust corner radii by
    // setting a clip region and then extending the rectangle beyond it.
    if (seamlessEdges != Qt::Edges()) {
        painter->setClipRect(rect);
    }

    if (roundCorners) {
        painter->setRenderHint(QPainter::Antialiasing);
        QRectF frameRect(rect);
        qreal radius(radiusOverride >= 0 ? radiusOverride : frameRadius(PenWidth::NoPen));

        frameRect.adjust( //
            seamlessEdges.testFlag(Qt::LeftEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::TopEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::RightEdge) ? radius : 0,
            seamlessEdges.testFlag(Qt::BottomEdge) ? radius : 0);

        // set pen
        if (outline.isValid()) {
            painter->setPen(outline);
            frameRect = strokedRect(frameRect);
            radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

        } else {
            painter->setPen(Qt::NoPen);
        }

        // render
        painter->drawRoundedRect(frameRect, radius, radius);

    } else {
        painter->setRenderHint(QPainter::Antialiasing, false);
        QRectF frameRect(rect);

        frameRect.adjust( //
            seamlessEdges.testFlag(Qt::LeftEdge) ? 1 : 0,
            seamlessEdges.testFlag(Qt::TopEdge) ? 1 : 0,
            seamlessEdges.testFlag(Qt::RightEdge) ? -1 : 0,
            seamlessEdges.testFlag(Qt::BottomEdge) ? -1 : 0);

        if (outline.isValid()) {
            painter->setPen(outline);
            frameRect.adjust(0, 0, -1, -1);

        } else {
            painter->setPen(Qt::NoPen);
        }

        painter->drawRect(frameRect);
    }

    painter->restore();
}

QRegion Helper::menuFrameRegion(const QMenu *widget)
{
    if (!widget) {
        return {};
    }

    const bool hasAlpha(hasAlphaChannel(widget));
    const auto seamlessEdges = menuSeamlessEdges(widget);
    const auto roundCorners = hasAlpha;

    if (roundCorners) {
        QRectF frameRect(widget->rect());

        qreal radius(AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuPopoverRadius
                         : AdwaitaMetrics::isAdwaitaMode()  ? AdwaitaMetrics::popoverRadius()
                                                            : Metrics::Frame_FrameRadius);

        frameRect.adjust( //
            seamlessEdges.testFlag(Qt::LeftEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::TopEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::RightEdge) ? radius : 0,
            seamlessEdges.testFlag(Qt::BottomEdge) ? radius : 0);

        // outline is always valid/drawn
        frameRect = strokedRect(frameRect);
        radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

        QPainterPath path;
        path.addRoundedRect(frameRect, radius, radius);
        return QRegion(path.toFillPolygon().toPolygon()).intersected(widget->rect());
    }

    return QRegion(widget->rect());
}

//______________________________________________________________________________
void Helper::renderButtonFrame(QPainter *painter,
                               const QRectF &rect,
                               const QPalette &palette,
                               const QHash<QByteArray, bool> &stateProperties,
                               qreal bgAnimation,
                               qreal penAnimation,
                               qreal focusAnimation) const
{
    bool enabled = stateProperties.value("enabled", true);
    bool visualFocus = stateProperties.value("visualFocus");
    bool hovered = stateProperties.value("hovered");
    bool down = stateProperties.value("down");
    bool checked = stateProperties.value("checked");
    bool flat = stateProperties.value("flat");
    bool defaultButton = stateProperties.value("defaultButton");
    bool hasNeutralHighlight = stateProperties.value("hasNeutralHighlight");
    bool isActiveWindow = stateProperties.value("isActiveWindow");
    const bool roundButton = stateProperties.value("roundButton");
    const bool squareButton = stateProperties.value("squareButton");
    const bool linkedLeft = stateProperties.value("linkedLeft");
    const bool linkedRight = stateProperties.value("linkedRight");
    const bool compactToolBarButton = stateProperties.value("compactToolBarButton");

    if (AdwaitaMetrics::isAdwaitaMode() && !enabled) {
        visualFocus = false;
        hovered = false;
        down = false;
    }

    const auto animationProgress = [](qreal opacity, bool isActive) {
        return opacity == AnimationData::OpacityInvalid ? (isActive ? 1.0 : 0.0) : qBound(0.0, opacity, 1.0);
    };
    const qreal hoverProgress = visualFocus && !hovered && !down ? 0.0 : animationProgress(penAnimation, hovered || down);
    const qreal pressedProgress = animationProgress(bgAnimation, down);
    const qreal focusProgress = animationProgress(focusAnimation, visualFocus);

    // don't render background if flat and not hovered, down, checked, or given visual focus
    if (flat && !(hovered || down || checked || visualFocus) && bgAnimation == AnimationData::OpacityInvalid && penAnimation == AnimationData::OpacityInvalid
        && focusProgress <= 0 && !AdwaitaMetrics::functionalDepthEnabled()) {
        return;
    }

    QRectF shadowedRect = this->shadowedRect(rect);
    QRectF frameRect = strokedRect(shadowedRect);
    // setting color group to work around KColorScheme feature
    const QColor &highlightColor = palette.color(!enabled ? QPalette::Disabled : QPalette::Active, QPalette::Highlight);
    QBrush bgBrush;
    QBrush penBrush;

    if (AdwaitaMetrics::isAdwaitaMode()) {
        if (AdwaitaMetrics::functionalDepthEnabled()) {
            shadowedRect = rect.adjusted(AdwaitaMetrics::DepthShadowHorizontalInset,
                                         AdwaitaMetrics::DepthShadowTopInset,
                                         -AdwaitaMetrics::DepthShadowHorizontalInset,
                                         -AdwaitaMetrics::DepthShadowBottomInset);
        }
        if (linkedLeft) {
            shadowedRect.setLeft(rect.left());
        }
        if (linkedRight) {
            shadowedRect.setRight(rect.right());
        }
        QPalette activePalette(palette);
        activePalette.setCurrentColorGroup(QPalette::Active);
        const QColor parentSurface = activePalette.window().color();
        const QColor parentTextColor = activePalette.windowText().color();
        const QColor buttonColor = activePalette.button().color();
        const QColor buttonTextColor = activePalette.buttonText().color();
        const QColor adwaitaHighlightColor = activePalette.highlight().color();
        const auto colorDifference = [](const QColor &left, const QColor &right) {
            return qAbs(left.red() - right.red()) + qAbs(left.green() - right.green()) + qAbs(left.blue() - right.blue());
        };
        // Explicit semantic palettes replace both roles, like GTK's opaque
        // suggested/destructive buttons. Neutral palettes keep their parent
        // plane and receive only the translucent Adwaita state tint.
        // The default button carries the accent pair (Style::drawPanelButtonCommandPrimitive),
        // whose label can equal the window's text.
        const bool opaqueSemanticButton =
            !flat && (defaultButton || (colorDifference(buttonColor, parentSurface) > 48 && colorDifference(buttonTextColor, parentTextColor) > 48));
        // Under depth a plain button is an object above its plane and wears the
        // palette's button colour, which BigStyle sets lighter than the plane.
        const bool raisedFace = !flat && AdwaitaMetrics::functionalDepthEnabled();
        painter->save();
        if (!enabled) {
            const qreal disabledOpacity = flat && !checked ? AdwaitaMetrics::StrongDisabledOpacity : AdwaitaMetrics::DisabledOpacity;
            painter->setOpacity(painter->opacity() * disabledOpacity);
        }
        if (flat) {
            qreal overlayAlpha;
            if (checked) {
                overlayAlpha =
                    AdwaitaMetrics::SelectedOverlayAlpha + (AdwaitaMetrics::SelectedHoverOverlayAlpha - AdwaitaMetrics::SelectedOverlayAlpha) * hoverProgress;
                overlayAlpha += (AdwaitaMetrics::SelectedPressedOverlayAlpha - overlayAlpha) * pressedProgress;
            } else {
                overlayAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverProgress;
                overlayAlpha += (AdwaitaMetrics::PressedOverlayAlpha - overlayAlpha) * pressedProgress;
            }
            bgBrush = alphaColor(buttonTextColor, overlayAlpha);
            penBrush = alphaColor(adwaitaHighlightColor, AdwaitaMetrics::FocusOutlineAlpha * focusProgress);
        } else {
            qreal overlayMix;
            // Under depth the relief shapes the raised face; hover and pressed
            // keep their overlays as state.
            const qreal restingMix = AdwaitaMetrics::functionalDepthEnabled() ? 0.0 : AdwaitaMetrics::ButtonFillMix;
            if (checked) {
                overlayMix = AdwaitaMetrics::ButtonCheckedMix + (AdwaitaMetrics::ButtonCheckedHoverMix - AdwaitaMetrics::ButtonCheckedMix) * hoverProgress;
                overlayMix += (AdwaitaMetrics::ButtonCheckedPressedMix - overlayMix) * pressedProgress;
            } else {
                overlayMix = restingMix + (AdwaitaMetrics::ButtonHoverMix - restingMix) * hoverProgress;
                overlayMix += (AdwaitaMetrics::ButtonPressedMix - overlayMix) * pressedProgress;
            }
            if (opaqueSemanticButton || raisedFace) {
                bgBrush = KColorUtils::mix(buttonColor, buttonTextColor, overlayMix);
            } else {
                bgBrush = alphaColor(buttonTextColor, overlayMix);
            }
            penBrush = alphaColor(adwaitaHighlightColor, AdwaitaMetrics::FocusOutlineAlpha * focusProgress);
        }

        const bool depth = AdwaitaMetrics::functionalDepthEnabled();
        if (!flat && focusProgress <= 0) {
            // Under depth the ring is part of the relief.
            penBrush = depth ? QBrush(Qt::NoBrush) : QBrush(alphaColor(buttonTextColor, AdwaitaMetrics::ButtonBorderAlpha));
        }

        const qreal roundRadius = std::max(rect.width(), rect.height()) / 2;
        const int outlineWidth = focusProgress > 0 ? AdwaitaMetrics::FocusOutlineWidth : PenWidth::Frame;
        frameRect = strokedRect(shadowedRect, outlineWidth);
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setBrush(bgBrush);
        painter->setPen(QPen(penBrush, outlineWidth));
        const qreal radius = squareButton ? 0
            : roundButton                 ? roundRadius
            : compactToolBarButton        ? AdwaitaMetrics::CompactToolButtonRadius
                                          : frameRadius(outlineWidth);
        Corners corners = AllCorners;
        if (linkedLeft) {
            corners &= ~CornersLeft;
        }
        if (linkedRight) {
            corners &= ~CornersRight;
        }
        const bool inset = down || checked;
        const qreal strength = enabled && isActiveWindow ? 1.0 : 0.5;
        // A flat button stands on a toolbar shelf, which is too shallow to cast onto.
        if (depth && !inset && !flat && enabled && !linkedLeft && !linkedRight) {
            renderDepthCast(painter, frameRect, corners, radius, strength);
        }
        painter->drawPath(roundedPath(frameRect, corners, radius));
        if (depth && inset) {
            renderDepthInset(painter, frameRect, corners, radius, true, strength);
        } else if (depth) {
            renderDepthRaised(painter, frameRect, corners, radius, focusProgress <= 0, strength);
        }
        if (linkedRight) {
            painter->setPen(QPen(alphaColor(buttonTextColor, AdwaitaMetrics::ButtonBorderAlpha), PenWidth::Frame));
            painter->drawLine(QPointF(frameRect.right(), frameRect.top() + 4), QPointF(frameRect.right(), frameRect.bottom() - 4));
        }
        painter->restore();
        return;
    }

    // Colors
    if (flat) {
        if (down && enabled) {
            bgBrush = alphaColor(highlightColor, highlightBackgroundAlpha);
        } else if (checked) {
            bgBrush = hasNeutralHighlight ? alphaColor(neutralText(palette), highlightBackgroundAlpha) : alphaColor(palette.buttonText().color(), 0.125);
            penBrush =
                hasNeutralHighlight ? neutralText(palette) : KColorUtils::mix(palette.button().color(), palette.buttonText().color(), frameIntensityBias());
        } else if (isActiveWindow && defaultButton) {
            bgBrush = alphaColor(highlightColor, 0.125);
            penBrush = KColorUtils::mix(highlightColor, KColorUtils::mix(palette.button().color(), palette.buttonText().color(), frameIntensityBias()), 0.5);
        } else {
            bgBrush = alphaColor(highlightColor, 0);
            penBrush = hasNeutralHighlight ? neutralText(palette) : bgBrush;
        }
    } else {
        if (down && enabled) {
            bgBrush = KColorUtils::mix(palette.button().color(), highlightColor, Metrics::Blend_Value);
        } else if (checked) {
            bgBrush = hasNeutralHighlight ? KColorUtils::mix(palette.button().color(), neutralText(palette), Metrics::Blend_Value)
                                          : KColorUtils::mix(palette.button().color(), palette.buttonText().color(), 0.125);
            penBrush =
                hasNeutralHighlight ? neutralText(palette) : KColorUtils::mix(palette.button().color(), palette.buttonText().color(), frameIntensityBias());
        } else if (isActiveWindow && defaultButton) {
            bgBrush = KColorUtils::mix(palette.button().color(), highlightColor, 0.2);
            penBrush = KColorUtils::mix(highlightColor, KColorUtils::mix(palette.button().color(), palette.buttonText().color(), frameIntensityBias()), 0.5);
        } else {
            bgBrush = palette.button().color();
            penBrush =
                hasNeutralHighlight ? neutralText(palette) : KColorUtils::mix(palette.button().color(), palette.buttonText().color(), frameIntensityBias());
        }
    }

    if ((hovered || visualFocus || down) && enabled) {
        penBrush = highlightColor;
    }

    // Animations
    if (bgAnimation != AnimationData::OpacityInvalid && enabled) {
        QColor color1 = bgBrush.color();
        QColor color2 =
            flat ? alphaColor(highlightColor, highlightBackgroundAlpha) : KColorUtils::mix(palette.button().color(), highlightColor, Metrics::Blend_Value);
        bgBrush = KColorUtils::mix(color1, color2, bgAnimation);
    }
    if (penAnimation != AnimationData::OpacityInvalid && enabled) {
        QColor color1 = penBrush.color();
        QColor color2 = highlightColor;
        penBrush = KColorUtils::mix(color1, color2, penAnimation);
    }

    const qreal roundRadius = std::max(rect.width(), rect.height()) / 2;

    // Gradient
    if (StyleConfigData::buttonGradient() && isActiveWindow && !(flat || down || hovered || checked) && enabled) {
        QLinearGradient bgGradient(frameRect.topLeft(), frameRect.bottomLeft());
        bgGradient.setColorAt(0, KColorUtils::mix(bgBrush.color(), Qt::white, 0.03125));
        bgGradient.setColorAt(0.5, bgBrush.color());
        bgGradient.setColorAt(1, KColorUtils::mix(bgBrush.color(), Qt::black, 0.03125));
        QLinearGradient penGradient(frameRect.topLeft(), frameRect.bottomLeft());
        penGradient.setColorAt(0, KColorUtils::mix(penBrush.color(), Qt::white, 0.03125));
        penGradient.setColorAt(1, KColorUtils::mix(penBrush.color(), Qt::black, 0.0625));
        bgBrush = bgGradient;
        penBrush = penGradient;
    }

    // Shadow
    if (isActiveWindow && !(flat || down || checked) && enabled) {
        const qreal shadowRadius = squareButton ? 0 : roundButton ? roundRadius : Metrics::Frame_FrameRadius - PenWidth::Shadow / 2;
        renderRoundedRectShadow(painter, shadowedRect, shadowColor(palette), shadowRadius);
    }

    // Render button
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(bgBrush);
    painter->setPen(QPen(penBrush, PenWidth::Frame));
    const qreal radius = squareButton ? 0 : roundButton ? roundRadius : frameRadius(PenWidth::Frame);
    painter->drawRoundedRect(frameRect, radius, radius);
}

//______________________________________________________________________________
namespace
{
QColor lightTone(qreal alpha)
{
    return QColor(255, 255, 255, qRound(255 * qBound(0.0, alpha, 1.0)));
}

QColor shadeTone(qreal alpha)
{
    return QColor(0, 0, 0, qRound(255 * qBound(0.0, alpha, 1.0)));
}

QColor castTone(qreal alpha)
{
    QColor tone = AdwaitaMetrics::depthRecipe().castTone;
    tone.setAlphaF(qBound(0.0, alpha, 1.0));
    return tone;
}

QColor edgeTone(qreal alpha)
{
    return AdwaitaMetrics::depthRecipe().edgeLit ? lightTone(alpha) : shadeTone(alpha);
}
}

//______________________________________________________________________________
void Helper::paintInsetShadow(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, QPointF offset, int blur, const QColor &color) const
{
    // CSS `inset <x> <y> <blur>` under a clip to the face: the strip the face
    // loses when shifted, softened by one strip per pixel of blur.
    if (color.alpha() == 0) {
        return;
    }
    const qreal length = qAbs(offset.x()) + qAbs(offset.y());
    const QPointF unit = offset / length;
    const int count = blur + 1;
    QColor layer(color);
    layer.setAlphaF(color.alphaF() / count);
    painter->setBrush(layer);
    const qreal margin = length + blur + 1;
    const QRectF outer = rect.adjusted(-margin, -margin, margin, margin);
    for (int index = 0; index < count; ++index) {
        const qreal shift = length - blur / 2.0 + index;
        if (shift <= 0) {
            continue;
        }
        QPainterPath band;
        band.setFillRule(Qt::OddEvenFill);
        band.addRect(outer);
        band.addPath(roundedPath(rect.translated(unit * shift), corners, radius));
        painter->drawPath(band);
    }
}

//______________________________________________________________________________
void Helper::paintCast(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, int offset, int blur, int spread, const QColor &color) const
{
    // CSS `0 <offset> <blur> <spread>`: one rounded rectangle per pixel of blur.
    const int first = spread - blur / 2;
    const int last = spread + blur / 2;
    QColor layer(color);
    layer.setAlphaF(color.alphaF() / (last - first + 1));
    painter->setBrush(layer);
    for (int grow = first; grow <= last; ++grow) {
        painter->drawPath(roundedPath(rect.adjusted(-grow, -grow, grow, grow).translated(0, offset), corners, qMax(0.0, radius + grow)));
    }
}

//______________________________________________________________________________
void Helper::renderDepthCast(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, qreal strength) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    const qreal contact = recipe.castAlpha * strength;
    if (contact <= 0) {
        return;
    }

    // Behind the face only: the face itself is translucent.
    QPainterPath outside;
    outside.setFillRule(Qt::OddEvenFill);
    outside.addRect(rect.adjusted(-16, -16, 16, 16));
    outside.addPath(roundedPath(rect, corners, radius));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(outside, Qt::IntersectClip);
    // A tight contact shadow and a wide ambient one with negative spread.
    paintCast(painter, rect, corners, radius, recipe.castOffset, qMax(1, recipe.castOffset), 0, castTone(qMax(0.02, contact / 3)));
    paintCast(painter, rect, corners, radius, recipe.castOffset + 1, recipe.castBlur + 4, -1, castTone(contact));
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderDepthRaised(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, bool ring, qreal strength) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    if (recipe.recessed) {
        renderDepthInset(painter, rect, corners, radius, false, strength, recipe.rim - 2);
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(roundedPath(rect, corners, radius), Qt::IntersectClip);

    if (recipe.faceLit > 0 || recipe.faceShade > 0) {
        QLinearGradient face(rect.topLeft(), rect.bottomLeft());
        face.setColorAt(0, lightTone(recipe.faceLit * strength));
        if (recipe.glossStop > 0) {
            // Two stops at one position: the gloss ends on a line, and the lower
            // half brightens toward the foot with light thrown back from below.
            face.setColorAt(recipe.glossStop, lightTone(qMax(0.01, recipe.faceLit / 3) * strength));
            face.setColorAt(qMin(1.0, recipe.glossStop + 0.001), shadeTone(recipe.faceShade * strength));
            face.setColorAt(1, shadeTone(qMax(0.01, recipe.faceShade / 2) * strength));
        } else {
            face.setColorAt(0.55, lightTone(0));
            face.setColorAt(0.551, shadeTone(0));
            face.setColorAt(1, shadeTone(recipe.faceShade * strength));
        }
        painter->setBrush(face);
        painter->drawRect(rect);
    }

    // Light from above: a lit band along the top, shade along the foot.
    const qreal highlight = recipe.highlightAlpha * strength;
    const qreal shade = recipe.shadeAlpha * strength;
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, 1), 0, lightTone(highlight));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, -1), 0, shadeTone(shade));
    if (recipe.rim > 0) {
        // A chamfer: the cut carries a little way in and down the sides.
        const int inner = recipe.rim + 1;
        paintInsetShadow(painter, rect, corners, radius, QPointF(0, inner), 0, lightTone(qMax(0.01, highlight / 3)));
        paintInsetShadow(painter, rect, corners, radius, QPointF(recipe.rim, 0), 0, lightTone(qMax(0.01, highlight / 4)));
        paintInsetShadow(painter, rect, corners, radius, QPointF(0, -inner), 0, shadeTone(qMax(0.01, shade / 3)));
        paintInsetShadow(painter, rect, corners, radius, QPointF(-recipe.rim, 0), 0, shadeTone(qMax(0.01, shade / 4)));
    }
    painter->restore();

    if (ring) {
        renderDepthRing(painter, rect, corners, radius, recipe.ringAlpha * strength);
    }
}

//______________________________________________________________________________
void Helper::renderDepthInset(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, bool pressed, qreal strength, int deeper) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    const int wall = (pressed ? 3 : 2) + deeper;
    const int wallReach = (pressed ? 5 : 4) + deeper;
    const int lip = 2;
    const int lipReach = pressed ? 4 : 3;
    // The identifying 3:1 edge is the shaded wall on a light palette and the
    // lit lip on a dark one. A muted field identifies nothing and keeps a ring.
    const bool muted = strength < 1.0;
    const qreal wallWeight = !muted && !recipe.edgeLit ? recipe.edgeAlpha : recipe.insetShadeAlpha * strength;
    const qreal lipWeight = !muted && recipe.edgeLit ? recipe.edgeAlpha : recipe.insetHighlightAlpha * strength;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(roundedPath(rect, corners, radius), Qt::IntersectClip);
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, wall), 0, shadeTone(wallWeight));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, wall + 1), wallReach, shadeTone(wallWeight / 2));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, -lip), 0, lightTone(lipWeight));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, -(lip + 1)), lipReach, lightTone(lipWeight / 2));
    painter->restore();

    if (muted) {
        renderDepthRing(painter, rect, corners, radius, recipe.ringAlpha * strength);
    }
}

//______________________________________________________________________________
void Helper::renderDepthRing(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, qreal alpha) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    // The face rect already sits on pixel centres: a one pixel pen along it
    // covers exactly the boundary row. Insetting it again splits the line
    // over two half-lit rows and halves its contrast.
    painter->setPen(QPen(edgeTone(alpha), PenWidth::Frame));
    painter->drawPath(roundedPath(rect, corners, radius));
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderDepthShelf(QPainter *painter, const QRectF &rect) const
{
    // The light falls across the top of the bar over a fixed distance, so a
    // tall toolbar is the ramp and then its plane. A style primitive cannot
    // paint outside its widget, so the fold sits on the bar's last row.
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    painter->save();
    // A translucent window is painted with CompositionMode_Source, which would
    // replace the bar's fill with the sweep's faint tones.
    painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter->setPen(Qt::NoPen);
    QLinearGradient sweep(rect.topLeft(), rect.topLeft() + QPointF(0, AdwaitaMetrics::DepthSweepReach));
    sweep.setColorAt(0, lightTone(recipe.sweepLit));
    sweep.setColorAt(1, shadeTone(recipe.sweepShade));
    painter->setBrush(sweep);
    painter->drawRect(rect);
    painter->setBrush(edgeTone(recipe.foldAlpha));
    painter->drawRect(QRectF(rect.left(), rect.bottom() - 1, rect.width(), 1));
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderToolBoxFrame(QPainter *painter, const QRectF &rect, int tabWidth, const QColor &outline) const
{
    if (!outline.isValid()) {
        return;
    }

    // round radius
    const qreal radius(frameRadius(PenWidth::Frame));
    const QSizeF cornerSize(2 * radius, 2 * radius);

    // if rect - tabwidth is even, need to increase tabWidth by 1 unit
    // for anti aliasing
    if (!((rect.toRect().width() - tabWidth) % 2)) {
        ++tabWidth;
    }

    // adjust rect for antialiasing
    QRectF baseRect(strokedRect(rect));

    // create path
    QPainterPath path;
    path.moveTo(0, baseRect.height() - 1);
    path.lineTo((baseRect.width() - tabWidth) / 2 - radius, baseRect.height() - 1);
    path.arcTo(QRectF(QPointF((baseRect.width() - tabWidth) / 2 - 2 * radius, baseRect.height() - 1 - 2 * radius), cornerSize), 270, 90);
    path.lineTo((baseRect.width() - tabWidth) / 2, radius);
    path.arcTo(QRectF(QPointF((baseRect.width() - tabWidth) / 2, 0), cornerSize), 180, -90);
    path.lineTo((baseRect.width() + tabWidth) / 2 - 1 - radius, 0);
    path.arcTo(QRectF(QPointF((baseRect.width() + tabWidth) / 2 - 1 - 2 * radius, 0), cornerSize), 90, -90);
    path.lineTo((baseRect.width() + tabWidth) / 2 - 1, baseRect.height() - 1 - radius);
    path.arcTo(QRectF(QPointF((baseRect.width() + tabWidth) / 2 - 1, baseRect.height() - 1 - 2 * radius), cornerSize), 180, 90);
    path.lineTo(baseRect.width() - 1, baseRect.height() - 1);

    // render
    painter->setRenderHints(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(outline);
    painter->translate(baseRect.topLeft());
    painter->drawPath(path);
}

//______________________________________________________________________________
void Helper::renderTabWidgetFrame(QPainter *painter, const QRectF &rect, const QColor &color, const QColor &outline, Corners corners) const
{
    painter->setRenderHint(QPainter::Antialiasing);

    QRectF frameRect(rect.adjusted(1, 1, -1, -1));
    qreal radius(frameRadius(PenWidth::NoPen));

    // set pen
    if (outline.isValid()) {
        painter->setPen(outline);
        frameRect = strokedRect(frameRect);
        radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

    } else {
        painter->setPen(Qt::NoPen);
    }

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // render
    QPainterPath path(roundedPath(frameRect, corners, radius));
    painter->drawPath(path);
}

//______________________________________________________________________________
void Helper::renderSelection(QPainter *painter, const QRectF &rect, const QColor &color, qreal radiusOverride) const
{
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    if (AdwaitaMetrics::isAdwaitaMode()) {
        const qreal radius = radiusOverride >= 0 ? radiusOverride : AdwaitaMetrics::selectionRadius();
        painter->drawRoundedRect(rect, radius, radius);
    } else {
        painter->drawRect(rect);
    }
}

//______________________________________________________________________________
void Helper::renderSeparator(QPainter *painter, const QRectF &rect, const QColor &color, bool vertical) const
{
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(color);

    if (vertical) {
        painter->translate(rect.width() / 2, 0);
        painter->drawLine(rect.topLeft(), rect.bottomLeft());

    } else {
        painter->translate(0, rect.height() / 2);
        painter->drawLine(rect.topLeft(), rect.topRight());
    }
}

//______________________________________________________________________________
void Helper::renderCheckBoxBackground(QPainter *painter,
                                      const QRectF &rect,
                                      const QPalette &palette,
                                      CheckBoxState state,
                                      bool mouseOver,
                                      bool neutalHighlight,
                                      bool sunken,
                                      qreal animation) const
{
    painter->save();

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    if (!AdwaitaMetrics::isAdwaitaMode()) {
        frameRect.adjust(2, 2, -2, -2);
    }
    frameRect = strokedRect(frameRect);

    auto transparent = neutalHighlight ? neutralText(palette) : palette.highlight().color();
    transparent.setAlphaF(highlightBackgroundAlpha);

    QBrush penBrush;
    if (neutalHighlight) {
        penBrush = neutralText(palette);
    } else if (state == CheckOn || state == CheckPartial) {
        penBrush = palette.highlight().color();
    } else if (AdwaitaMetrics::isAdwaitaMode()) {
        auto trough = palette.color(QPalette::WindowText);
        trough.setAlphaF(sunken          ? AdwaitaMetrics::TroughPressedOverlayAlpha
                             : mouseOver ? AdwaitaMetrics::TroughHoverOverlayAlpha
                                         : AdwaitaMetrics::TroughOverlayAlpha);
        penBrush = trough;
    } else {
        penBrush = separatorColor(palette);
    }
    painter->setPen(sunken && AdwaitaMetrics::isAdwaitaMode() && state == CheckOff ? Qt::NoPen
                                                                                   : QPen(penBrush, AdwaitaMetrics::isAdwaitaMode() ? 2 : PenWidth::Frame));

    const auto radius = Metrics::CheckBox_Radius;
    QColor adwaitaAccent = palette.color(QPalette::Active, QPalette::Highlight);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaAccent = KColorUtils::mix(palette.color(QPalette::Active, QPalette::Base), adwaitaAccent, AdwaitaMetrics::DisabledOpacity);
    }

    switch (state) {
    case CheckOff:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            auto surface = palette.color(QPalette::Base);
            if (mouseOver || sunken) {
                auto overlay = palette.color(QPalette::WindowText);
                overlay.setAlphaF(sunken ? AdwaitaMetrics::PressedOverlayAlpha : AdwaitaMetrics::HoverOverlayAlpha);
                surface = KColorUtils::overlayColors(surface, overlay);
            }
            painter->setBrush(surface);
        } else {
            painter->setBrush(palette.button().color().darker(sunken ? radioCheckSunkenDarkeningFactor : 100));
        }
        painter->drawRoundedRect(frameRect, radius, radius);
        break;

    case CheckPartial:
    case CheckOn:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            if (sunken) {
                adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, shadowColor(palette, AdwaitaMetrics::SliderShadowAlpha));
            } else if (mouseOver) {
                auto overlay = palette.color(QPalette::HighlightedText);
                overlay.setAlphaF(AdwaitaMetrics::SelectedOverlayAlpha);
                adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, overlay);
            }
            painter->setBrush(adwaitaAccent);
        } else {
            painter->setBrush(transparent.darker(sunken ? radioCheckSunkenDarkeningFactor : 100));
        }
        painter->drawRoundedRect(frameRect, radius, radius);
        break;

    case CheckAnimated:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            auto animatedOutline = palette.color(QPalette::WindowText);
            animatedOutline.setAlphaF(AdwaitaMetrics::TroughOverlayAlpha * (1 - animation));
            painter->setPen(QPen(animatedOutline, 2));
            adwaitaAccent.setAlphaF(adwaitaAccent.alphaF() * animation);
            painter->setBrush(adwaitaAccent);
        } else {
            painter->setBrush(palette.button().color().darker(sunken ? radioCheckSunkenDarkeningFactor : 100));
            painter->drawRoundedRect(frameRect, radius, radius);
            painter->setBrush(transparent);
            painter->setOpacity(animation);
        }
        painter->drawRoundedRect(frameRect, radius, radius);
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderCheckBox(QPainter *painter,
                            const QRectF &rect,
                            const QPalette &palette,
                            bool mouseOver,
                            CheckBoxState state,
                            CheckBoxState target,
                            bool neutalHighlight,
                            bool sunken,
                            qreal animation,
                            qreal hoverAnimation) const
{
    Q_UNUSED(sunken)

    painter->save();

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect and radius
    QRectF frameRect(rect);
    if (!AdwaitaMetrics::isAdwaitaMode()) {
        frameRect.adjust(2, 2, -2, -2);
    }

    if (mouseOver && !AdwaitaMetrics::isAdwaitaMode()) {
        painter->save();

        if (hoverAnimation != AnimationData::OpacityInvalid) {
            painter->setOpacity(hoverAnimation);
        }

        painter->setPen(QPen(neutalHighlight ? neutralText(palette).lighter() : focusColor(palette), PenWidth::Frame));
        painter->setBrush(Qt::NoBrush);

        painter->drawRoundedRect(frameRect.adjusted(0.5, 0.5, -0.5, -0.5), Metrics::CheckBox_Radius, Metrics::CheckBox_Radius);

        painter->restore();
    }

    // check
    auto leftPoint = frameRect.center();
    leftPoint.setX(frameRect.left() + (AdwaitaMetrics::isAdwaitaMode() ? 3.5 : 4));

    auto bottomPoint = frameRect.center();
    bottomPoint.setX(bottomPoint.x() - (AdwaitaMetrics::isAdwaitaMode() ? 1.5 : 1));
    bottomPoint.setY(frameRect.bottom() - (AdwaitaMetrics::isAdwaitaMode() ? 4 : 5));

    auto rightPoint = frameRect.center();
    rightPoint.setX(rightPoint.x() + (AdwaitaMetrics::isAdwaitaMode() ? 5.5 : 4.5));
    rightPoint.setY(frameRect.top() + (AdwaitaMetrics::isAdwaitaMode() ? 4.5 : 5.5));

    QPainterPath path;
    path.moveTo(leftPoint);
    path.lineTo(bottomPoint);
    path.lineTo(rightPoint);

    // dots
    auto centerDot = QRectF(frameRect.center(), QSize(2, 2));
    centerDot.adjust(-1, -1, -1, -1);
    auto leftDot = centerDot.adjusted(-4, 0, -4, 0);
    auto rightDot = centerDot.adjusted(4, 0, 4, 0);

    painter->setPen(Qt::transparent);
    painter->setBrush(Qt::transparent);

    QColor adwaitaMark = palette.color(QPalette::Active, QPalette::HighlightedText);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaMark.setAlphaF(0.5);
    }
    auto checkPen = QPen(AdwaitaMetrics::isAdwaitaMode() ? QBrush(adwaitaMark) : palette.text(), PenWidth::Frame * 2);
    checkPen.setJoinStyle(Qt::MiterJoin);

    switch (state) {
    case CheckOff:
        break;
    case CheckOn:
        painter->setPen(checkPen);
        painter->drawPath(path);
        break;
    case CheckPartial:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            painter->setBrush(adwaitaMark);
            painter->drawRoundedRect(frameRect.adjusted(4, frameRect.height() / 2 - 2, -4, -(frameRect.height() / 2 - 2)), 2, 2);
        } else {
            painter->setBrush(palette.text());
            painter->drawRect(leftDot);
            painter->drawRect(centerDot);
            painter->drawRect(rightDot);
        }
        break;
    case CheckAnimated:
        checkPen.setDashPattern({path.length() * animation, path.length()});

        switch (target) {
        case CheckOff:
            break;
        case CheckOn:
            painter->setPen(checkPen);
            painter->drawPath(path);
            break;
        case CheckPartial:
            if (animation >= 3.0 / 3.0) {
                painter->drawRect(rightDot);
            }
            if (animation >= 2.0 / 3.0) {
                painter->drawRect(centerDot);
            }
            if (animation >= 1.0 / 3.0) {
                painter->drawRect(leftDot);
            }
            break;
        case CheckAnimated:
            break;
        }
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderRadioButtonBackground(QPainter *painter,
                                         const QRectF &rect,
                                         const QPalette &palette,
                                         RadioButtonState state,
                                         bool mouseOver,
                                         bool neutalHighlight,
                                         bool sunken,
                                         qreal animation) const
{
    painter->save();

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    if (!AdwaitaMetrics::isAdwaitaMode()) {
        frameRect.adjust(2, 2, -2, -2);
    }
    frameRect.adjust(0.5, 0.5, -0.5, -0.5);

    auto transparent = neutalHighlight ? neutralText(palette) : palette.highlight().color();
    transparent.setAlphaF(highlightBackgroundAlpha);
    QColor adwaitaAccent = palette.color(QPalette::Active, QPalette::Highlight);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaAccent = KColorUtils::mix(palette.color(QPalette::Active, QPalette::Base), adwaitaAccent, AdwaitaMetrics::DisabledOpacity);
    }

    QBrush penBrush;
    if (neutalHighlight) {
        penBrush = neutralText(palette);
    } else if (state == RadioOn) {
        penBrush = palette.highlight().color();
    } else if (AdwaitaMetrics::isAdwaitaMode()) {
        auto trough = palette.color(QPalette::WindowText);
        trough.setAlphaF(sunken          ? AdwaitaMetrics::TroughPressedOverlayAlpha
                             : mouseOver ? AdwaitaMetrics::TroughHoverOverlayAlpha
                                         : AdwaitaMetrics::TroughOverlayAlpha);
        penBrush = trough;
    } else {
        penBrush = separatorColor(palette);
    }
    painter->setPen(sunken && AdwaitaMetrics::isAdwaitaMode() && state == RadioOff ? Qt::NoPen
                                                                                   : QPen(penBrush, AdwaitaMetrics::isAdwaitaMode() ? 2 : PenWidth::Frame));

    switch (state) {
    case RadioOff:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            auto surface = palette.color(QPalette::Base);
            if (mouseOver || sunken) {
                auto overlay = palette.color(QPalette::WindowText);
                overlay.setAlphaF(sunken ? AdwaitaMetrics::PressedOverlayAlpha : AdwaitaMetrics::HoverOverlayAlpha);
                surface = KColorUtils::overlayColors(surface, overlay);
            }
            painter->setBrush(surface);
        } else {
            painter->setBrush(palette.button().color().darker(sunken ? radioCheckSunkenDarkeningFactor : 100));
        }
        painter->drawEllipse(frameRect);
        break;
    case RadioOn:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            if (sunken) {
                adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, shadowColor(palette, AdwaitaMetrics::SliderShadowAlpha));
            } else if (mouseOver) {
                auto overlay = palette.color(QPalette::HighlightedText);
                overlay.setAlphaF(AdwaitaMetrics::SelectedOverlayAlpha);
                adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, overlay);
            }
            painter->setBrush(adwaitaAccent);
        } else {
            painter->setBrush(transparent.darker(sunken ? radioCheckSunkenDarkeningFactor : 100));
        }
        painter->drawEllipse(frameRect);
        break;
    case RadioAnimated:
        if (AdwaitaMetrics::isAdwaitaMode()) {
            auto animatedOutline = palette.color(QPalette::WindowText);
            animatedOutline.setAlphaF(AdwaitaMetrics::TroughOverlayAlpha * (1 - animation));
            painter->setPen(QPen(animatedOutline, 2));
            adwaitaAccent.setAlphaF(adwaitaAccent.alphaF() * animation);
            painter->setBrush(adwaitaAccent);
        } else {
            painter->setBrush(palette.button().color().darker(sunken ? radioCheckSunkenDarkeningFactor : 100));
            painter->drawEllipse(frameRect);
            painter->setBrush(transparent);
            painter->setOpacity(animation);
        }
        painter->drawEllipse(frameRect);
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderRadioButton(QPainter *painter,
                               const QRectF &rect,
                               const QPalette &palette,
                               bool mouseOver,
                               RadioButtonState state,
                               bool neutralHighlight,
                               bool sunken,
                               qreal animation,
                               qreal animationHover) const
{
    Q_UNUSED(sunken)

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    frameRect.adjust(1, 1, -1, -1);

    if (mouseOver && !AdwaitaMetrics::isAdwaitaMode()) {
        painter->save();

        if (animationHover != AnimationData::OpacityInvalid) {
            painter->setOpacity(animationHover);
        }

        painter->setPen(QPen(neutralHighlight ? neutralText(palette).lighter() : focusColor(palette), PenWidth::Frame));
        painter->setBrush(Qt::NoBrush);

        const QRectF contentRect(frameRect.adjusted(1, 1, -1, -1).adjusted(0.5, 0.5, -0.5, -0.5));
        painter->drawEllipse(contentRect);

        painter->restore();
    }

    QColor adwaitaMark = palette.color(QPalette::Active, QPalette::HighlightedText);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaMark.setAlphaF(0.5);
    }
    painter->setBrush(AdwaitaMetrics::isAdwaitaMode() ? QBrush(adwaitaMark) : palette.text());
    painter->setPen(Qt::NoPen);

    const int radius = AdwaitaMetrics::isAdwaitaMode() ? 4 : (std::min(frameRect.width(), frameRect.height()) - 12) / 2;
    const QPointF center = frameRect.center();

    // mark
    switch (state) {
    case RadioOn:
        painter->drawEllipse(center, radius, radius);
        break;
    case RadioAnimated: {
        const qreal animationRadius = radius * animation;
        painter->drawEllipse(center, animationRadius, animationRadius);
        break;
    }
    default:
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderSliderGroove(QPainter *painter, const QRectF &rect, const QColor &fg, const QColor &bg) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    QRectF baseRect(rect);
    baseRect.adjust(0.5, 0.5, -0.5, -0.5);
    qreal radius;
    if (Metrics::Frame_FrameRadius < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * (AdwaitaMetrics::isAdwaitaMode() ? AdwaitaMetrics::SliderGrooveThickness : Metrics::Slider_GrooveThickness);
    }

    if (AdwaitaMetrics::isAdwaitaMode()) {
        if (fg.isValid()) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(fg);
            painter->drawRoundedRect(baseRect, radius, radius);
        }
        return;
    }

    if (fg.isValid()) {
        painter->setPen(QPen(transparentize(fg, frameIntensityBias()), PenWidth::Frame));
        painter->setBrush(KColorUtils::overlayColors(bg, alphaColor(fg, 0.7)));
        painter->drawRoundedRect(baseRect, radius, radius);
    }
}

//______________________________________________________________________________
void Helper::renderDialGroove(QPainter *painter, const QRectF &rect, const QColor &fg, const QColor &bg, qreal first, qreal last) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);

    // content
    if (fg.isValid()) {
        const qreal penWidth(AdwaitaMetrics::isAdwaitaMode() ? AdwaitaMetrics::SliderGrooveThickness : Metrics::Slider_GrooveThickness);
        const QRectF grooveRect(rect.adjusted(penWidth / 2, penWidth / 2, -penWidth / 2, -penWidth / 2));

        // setup angles
        const int angleStart(first * 180 * 16 / M_PI);
        const int angleSpan((last - first) * 180 * 16 / M_PI);
        if (AdwaitaMetrics::isAdwaitaMode()) {
            painter->setPen(QPen(fg, penWidth, Qt::SolidLine, Qt::RoundCap));
            painter->setBrush(Qt::NoBrush);
            painter->drawArc(grooveRect, angleStart, angleSpan);
            return;
        }
        const QPen bgPen(fg, penWidth, Qt::SolidLine, Qt::RoundCap);
        const QPen fgPen(transparentize(KColorUtils::overlayColors(bg, alphaColor(fg, 0.5)), frameIntensityBias()), penWidth - 2, Qt::SolidLine, Qt::RoundCap);

        // setup pen
        if (angleSpan != 0) {
            painter->setPen(bgPen);
            painter->setBrush(Qt::NoBrush);
            painter->drawArc(grooveRect, angleStart, angleSpan);
            painter->setPen(fgPen);
            painter->drawArc(grooveRect, angleStart, angleSpan);
        }
    }
}

//______________________________________________________________________________
void Helper::initSliderStyleOption(const QSlider *slider, QStyleOptionSlider *option) const
{
    option->initFrom(slider);
    option->subControls = QStyle::SC_None;
    option->activeSubControls = QStyle::SC_None;
    option->orientation = slider->orientation();
    option->maximum = slider->maximum();
    option->minimum = slider->minimum();
    option->tickPosition = slider->tickPosition();
    option->tickInterval = slider->tickInterval();
    option->upsideDown = (slider->orientation() == Qt::Horizontal) //
        ? (slider->invertedAppearance() != (option->direction == Qt::RightToLeft))
        : (!slider->invertedAppearance());
    option->direction = Qt::LeftToRight; // we use the upsideDown option instead
    option->sliderPosition = slider->sliderPosition();
    option->sliderValue = slider->value();
    option->singleStep = slider->singleStep();
    option->pageStep = slider->pageStep();
    if (slider->orientation() == Qt::Horizontal) {
        option->state |= QStyle::State_Horizontal;
    }
    // Can't fetch activeSubControls, because it's private API
}

// modified from https://github.com/qt/qtbase/blob/dev/src/widgets/widgets/qscrollbar.cpp for Klassy
void Helper::initScrollBarStyleOption(const QScrollBar *scrollBar, QStyleOptionSlider *option) const
{
    option->initFrom(scrollBar);
    option->subControls = QStyle::SC_None;
    option->activeSubControls = QStyle::SC_None;
    option->orientation = scrollBar->orientation();
    option->minimum = scrollBar->minimum();
    option->maximum = scrollBar->maximum();
    option->sliderPosition = scrollBar->sliderPosition();
    option->sliderValue = scrollBar->value();
    option->singleStep = scrollBar->singleStep();
    option->pageStep = scrollBar->pageStep();
    option->upsideDown = scrollBar->invertedAppearance();
    if (scrollBar->orientation() == Qt::Horizontal) {
        option->state |= QStyle::State_Horizontal;
    }
}

//______________________________________________________________________________
QRectF Helper::pathForSliderHandleFocusFrame(QPainterPath &focusFramePath, const QRectF &rect, int hmargin, int vmargin) const
{
    // Mimics path and adjustments of renderSliderHandle
    QRectF frameRect(rect);
    frameRect.translate(hmargin, vmargin);
    frameRect.adjust(1, 1, -1, -1);
    frameRect = strokedRect(frameRect);
    focusFramePath.addEllipse(frameRect);
    frameRect.adjust(-hmargin, -vmargin, hmargin, vmargin);
    focusFramePath.addEllipse(frameRect);
    return frameRect;
}

//______________________________________________________________________________
void Helper::renderSliderHandle(QPainter *painter, const QRectF &rect, const QColor &color, const QColor &outline, const QColor &shadow, bool sunken) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    if (!AdwaitaMetrics::isAdwaitaMode() && Metrics::Frame_FrameRadius >= 0.4) {
        frameRect.adjust(1, 1, -1, -1);
    }
    // shadow
    if (!sunken) {
        renderEllipseShadow(painter, frameRect, shadow);
    }

    // set pen
    if (outline.isValid()) {
        painter->setPen(QPen(outline, PenWidth::Frame));
        frameRect = strokedRect(frameRect);

    } else {
        painter->setPen(Qt::NoPen);
    }

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // render
    painter->drawEllipse(frameRect);
}

//______________________________________________________________________________
void Helper::renderProgressBarGroove(QPainter *painter, const QRectF &rect, const QColor &fg, const QColor &bg) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    QRectF baseRect(rect);
    baseRect.adjust(0.5, 0.5, -0.5, -0.5);
    qreal radius;
    if (Metrics::Frame_FrameRadius < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * Metrics::ProgressBar_Thickness;
    }

    // content
    if (fg.isValid()) {
        painter->setPen(QPen(transparentize(fg, frameIntensityBias()), PenWidth::Frame));
        painter->setBrush(KColorUtils::overlayColors(bg, alphaColor(fg, 0.7)));
        painter->drawRoundedRect(baseRect, radius, radius);
    }
}

//______________________________________________________________________________
void Helper::renderProgressBarBusyContents(QPainter *painter,
                                           const QRectF &rect,
                                           const QColor &first,
                                           const QColor &second,
                                           bool horizontal,
                                           bool reverse,
                                           int progress) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);
    qreal radius;
    if (Metrics::Frame_FrameRadius < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * Metrics::ProgressBar_Thickness;
    }

    // setup brush
    QPixmap pixmap(horizontal ? 2 * Metrics::ProgressBar_BusyIndicatorSize : 1, horizontal ? 1 : 2 * Metrics::ProgressBar_BusyIndicatorSize);
    pixmap.fill(second);
    if (horizontal) {
        QPainter painter(&pixmap);
        painter.setBrush(first);
        painter.setPen(Qt::NoPen);

        progress %= 2 * Metrics::ProgressBar_BusyIndicatorSize;
        if (reverse) {
            progress = 2 * Metrics::ProgressBar_BusyIndicatorSize - progress - 1;
        }
        painter.drawRect(QRect(0, 0, Metrics::ProgressBar_BusyIndicatorSize, 1).translated(progress, 0));

        if (progress > Metrics::ProgressBar_BusyIndicatorSize) {
            painter.drawRect(QRect(0, 0, Metrics::ProgressBar_BusyIndicatorSize, 1).translated(progress - 2 * Metrics::ProgressBar_BusyIndicatorSize, 0));
        }

    } else {
        QPainter painter(&pixmap);
        painter.setBrush(first);
        painter.setPen(Qt::NoPen);

        progress %= 2 * Metrics::ProgressBar_BusyIndicatorSize;
        progress = 2 * Metrics::ProgressBar_BusyIndicatorSize - progress - 1;
        painter.drawRect(QRect(0, 0, 1, Metrics::ProgressBar_BusyIndicatorSize).translated(0, progress));

        if (progress > Metrics::ProgressBar_BusyIndicatorSize) {
            painter.drawRect(QRect(0, 0, 1, Metrics::ProgressBar_BusyIndicatorSize).translated(0, progress - 2 * Metrics::ProgressBar_BusyIndicatorSize));
        }
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(pixmap);
    painter->drawRoundedRect(baseRect, radius, radius);
}

//______________________________________________________________________________
void Helper::renderScrollBarHandle(QPainter *painter, const QRectF &rect, const QColor &fg, const QColor &bg) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);
    // const qreal radius( 0.5 * std::min({baseRect.width(), baseRect.height(), (qreal)Metrics::ScrollBar_SliderWidth}) );

    qreal radius;
    if (Metrics::Frame_FrameRadius < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * std::min({baseRect.width(), baseRect.height()});
    }

    if (AdwaitaMetrics::isAdwaitaMode()) {
        if (fg.isValid()) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(fg);
            painter->drawRoundedRect(baseRect, radius, radius);
        }
        return;
    }

    painter->setPen(Qt::NoPen);
    painter->setPen(QPen(fg, 1.001));
    painter->setBrush(KColorUtils::overlayColors(bg, alphaColor(fg, 0.5)));
    painter->drawRoundedRect(strokedRect(baseRect), radius, radius);
}

void Helper::renderScrollBarGroove(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    // check for negative size, possible with squeezed controls
    if (!rect.isValid()) {
        return;
    }

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);
    // const qreal radius( 0.5 * std::min({baseRect.width(), baseRect.height(), (qreal)Metrics::ScrollBar_SliderWidth}) );
    qreal radius;
    if (Metrics::Frame_FrameRadius < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * std::min({baseRect.width(), baseRect.height()});
    }

    if (AdwaitaMetrics::isAdwaitaMode()) {
        if (color.isValid()) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(color);
            painter->drawRoundedRect(baseRect, radius, radius);
        }
        return;
    }

    // content
    if (color.isValid()) {
        painter->setPen(Qt::NoPen);
        auto bg = color;
        bg.setAlphaF(bg.alphaF() / 2.0);
        painter->setBrush(bg);
        painter->setPen(QPen(color, 1.001));
        painter->drawRoundedRect(strokedRect(baseRect), radius, radius);
    }
}

//______________________________________________________________________________
void Helper::renderScrollBarBorder(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    // content
    if (color.isValid()) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawRect(rect);
    }
}

//______________________________________________________________________________
void Helper::renderTabBarTab(QPainter *painter,
                             const QRectF &rect,
                             const QPalette &palette,
                             const QHash<QByteArray, bool> &stateProperties,
                             Corners corners,
                             qreal hoverAnimation,
                             qreal pressedAnimation,
                             qreal focusAnimation) const
{
    bool enabled = stateProperties.value("enabled", true);
    bool visualFocus = stateProperties.value("visualFocus");
    bool hovered = stateProperties.value("hovered");
    bool down = stateProperties.value("down");
    bool selected = stateProperties.value("selected");
    bool documentMode = stateProperties.value("documentMode");
    bool north = stateProperties.value("north");
    bool south = stateProperties.value("south");
    bool west = stateProperties.value("west");
    bool east = stateProperties.value("east");
    bool isFirst = stateProperties.value("isFirst");
    bool isRightOfSelected = stateProperties.value("isRightOfSelected");
    bool reverseLayout = stateProperties.value("reverseLayout");
    const bool hoverAnimated = hoverAnimation != AnimationData::OpacityInvalid;
    const bool pressedAnimated = pressedAnimation != AnimationData::OpacityInvalid;
    bool isQtQuickControl = stateProperties.value("isQtQuickControl");
    bool hasAlteredBackground = stateProperties.value("hasAlteredBackground");

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);
    QRectF frameRect = rect;
    QColor bgBrush;

    if (AdwaitaMetrics::isAdwaitaMode()) {
        painter->save();
        const QColor textColor = palette.color(QPalette::WindowText);
        const qreal hoverOpacity = hoverAnimated ? hoverAnimation : (enabled && hovered ? 1.0 : 0.0);
        const qreal pressedOpacity = pressedAnimated ? pressedAnimation : (enabled && down ? 1.0 : 0.0);
        if (!enabled) {
            painter->setOpacity(painter->opacity() * AdwaitaMetrics::DisabledOpacity);
        }

        if (AdwaitaMetrics::functionalDepthEnabled()) {
            // Under depth the current tab is a raised face, as a resting button
            // is, and the others lie in the strip with only their state overlays.
            if (selected) {
                const qreal hoverMix = AdwaitaMetrics::ButtonHoverMix * hoverOpacity;
                const qreal selectedMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedOpacity;
                painter->setBrush(KColorUtils::mix(palette.color(QPalette::Button), textColor, selectedMix));
            } else {
                const qreal hoverAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
                painter->setBrush(alphaColor(textColor, hoverAlpha + (AdwaitaMetrics::PressedOverlayAlpha - hoverAlpha) * pressedOpacity));
            }
        } else if (documentMode) {
            if (selected) {
                const qreal hoverMix = AdwaitaMetrics::DocumentTabSelectedMix
                    + (AdwaitaMetrics::SelectedHoverOverlayAlpha - AdwaitaMetrics::DocumentTabSelectedMix) * hoverOpacity;
                const qreal selectedMix = hoverMix + (AdwaitaMetrics::SelectedPressedOverlayAlpha - hoverMix) * pressedOpacity;
                painter->setBrush(KColorUtils::mix(palette.color(QPalette::Window), textColor, selectedMix));
            } else {
                const qreal hoverAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
                const qreal backgroundAlpha = hoverAlpha + (AdwaitaMetrics::PressedOverlayAlpha - hoverAlpha) * pressedOpacity;
                painter->setBrush(alphaColor(textColor, backgroundAlpha));
            }
        } else {
            if (selected) {
                const qreal hoverMix = AdwaitaMetrics::TabSelectedMix + (AdwaitaMetrics::ButtonHoverMix - AdwaitaMetrics::TabSelectedMix) * hoverOpacity;
                const qreal selectedMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedOpacity;
                painter->setBrush(KColorUtils::mix(palette.color(QPalette::Window), textColor, selectedMix));
            } else {
                const qreal hoverMix = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
                const qreal fillMix = hoverMix + (AdwaitaMetrics::PressedOverlayAlpha - hoverMix) * pressedOpacity;
                painter->setBrush(alphaColor(textColor, fillMix));
            }
        }

        const qreal focusOpacity = focusAnimation != AnimationData::OpacityInvalid ? focusAnimation : (visualFocus ? 1.0 : 0.0);
        const bool hasSubtleOutline = selected && !AdwaitaMetrics::functionalDepthEnabled();
        const int outlineWidth = focusOpacity > 0 ? AdwaitaMetrics::FocusOutlineWidth : PenWidth::Frame;
        painter->setPen(focusOpacity > 0 ? QPen(alphaColor(palette.color(QPalette::Highlight), AdwaitaMetrics::FocusOutlineAlpha * focusOpacity), outlineWidth)
                            : hasSubtleOutline ? QPen(alphaColor(textColor, AdwaitaMetrics::ButtonBorderAlpha), outlineWidth)
                                               : Qt::NoPen);
        if (focusOpacity > 0 || hasSubtleOutline) {
            frameRect = strokedRect(frameRect, outlineWidth);
        }
        const Corners tabCorners = documentMode ? AllCorners : corners;
        painter->drawPath(roundedPath(frameRect, tabCorners, AdwaitaMetrics::tabRadius()));
        // The current tab stands up from the strip and the others lie in it.
        const bool tabDepth = AdwaitaMetrics::functionalDepthEnabled();
        if (tabDepth && down) {
            renderDepthInset(painter, frameRect, tabCorners, AdwaitaMetrics::tabRadius(), true);
        } else if (tabDepth && selected) {
            renderDepthRaised(painter, frameRect, tabCorners, AdwaitaMetrics::tabRadius(), focusOpacity <= 0, enabled ? 1.0 : 0.5);
        }
        if (documentMode && !AdwaitaMetrics::functionalDepthEnabled() && !selected && !isFirst && !isRightOfSelected && !(hovered || down)) {
            const QColor separator = alphaColor(textColor, AdwaitaMetrics::BorderAlpha);
            painter->setPen(QPen(separator, PenWidth::Frame));
            if (north || south) {
                const qreal x = reverseLayout ? frameRect.right() : frameRect.left();
                painter->drawLine(QPointF(x, frameRect.top() + 6), QPointF(x, frameRect.bottom() - 6));
            } else {
                painter->drawLine(QPointF(frameRect.left() + 6, frameRect.top()), QPointF(frameRect.right() - 6, frameRect.top()));
            }
        }
        painter->restore();
        return;
    }

    if (selected) {
        // overlap border
        // This covers just enough of the border, so that both the border and its
        // antialiasing effect is covered. On 100% scale it does nothing
        const qreal overlap = devicePixelRatio(painter) * devicePixelRatio(painter);
        frameRect.adjust(east ? -overlap : 0, south ? -overlap : 0, west ? overlap : 0, north ? overlap : 0);

        if (documentMode && !isQtQuickControl && !hasAlteredBackground) {
            bgBrush = palette.color(QPalette::Window);
        } else {
            bgBrush = frameBackgroundColor(palette);
        }
        QColor penBrush = KColorUtils::mix(bgBrush, palette.color(QPalette::WindowText), frameIntensityBias());
        painter->setBrush(bgBrush);
        painter->setPen(QPen(penBrush, PenWidth::Frame));
        QRectF highlightRect = frameRect;
        if (north || south) {
            // highlightRect.setHeight(Metrics::Frame_FrameRadius);
            highlightRect.setHeight(3);
        } else if (west || east) {
            // highlightRect.setWidth(Metrics::Frame_FrameRadius);
            highlightRect.setWidth(3);
        }
        if (south) {
            highlightRect.moveBottom(frameRect.bottom());
        } else if (east) {
            highlightRect.moveRight(frameRect.right());
        }
        QPainterPath path = roundedPath(strokedRect(frameRect), corners, frameRadius(PenWidth::Frame));
        painter->drawPath(path);
        QPainterPath highlightPath = roundedPath(highlightRect, corners, Metrics::Frame_FrameRadius);
        QPainterPath highlightClip;
        highlightClip.addRect(highlightRect);
        highlightPath = highlightPath.intersected(highlightClip);
        painter->setBrush(palette.color(QPalette::Highlight));
        painter->setPen(Qt::NoPen);
        painter->drawPath(highlightPath);
    } else {
        // don't overlap border
        // Since we don't set the rectangle as strokedRect here, modify only one side of it
        // the same amount strokedRect method would, to make it snap next to the border
        const qreal overlap = PenWidth::Frame;
        frameRect.adjust(east ? overlap : 0, south ? overlap : 0, west ? -overlap : 0, north ? -overlap : 0);

        const auto windowColor = palette.color(QPalette::Window);
        bgBrush = windowColor.darker(120);
        const auto hover = alphaColor(hoverColor(palette), 0.2);
        if (hoverAnimated) {
            bgBrush = KColorUtils::mix(bgBrush, hover, hoverAnimation);
        } else if (enabled && hovered && !selected) {
            bgBrush = hover;
        }
        painter->setBrush(bgBrush);
        painter->setPen(Qt::NoPen);
        QPainterPath path = roundedPath(frameRect, corners, Metrics::Frame_FrameRadius);
        painter->drawPath(path);
    }
}

//______________________________________________________________________________
void Helper::renderArrow(QPainter *painter, const QRectF &rect, const QColor &color, ArrowOrientation orientation) const
{
    if (AdwaitaMetrics::isAdwaitaMode()) {
        renderDisclosureArrow(painter, rect, color, orientation);
        return;
    }

    int size = std::min({rect.toRect().width(), rect.toRect().height(), Metrics::ArrowSize});
    // No point in trying to draw if it's too small
    if (size <= 0) {
        return;
    }

    qreal penOffset = PenWidth::Symbol / 2.0;
    qreal center = size / 2.0;
    qreal maxExtent = size * 0.75;
    qreal minExtent = size / 4.0;
    qreal sizeOffset = 0;
    int remainder = size % 4;
    if (remainder == 2) {
        sizeOffset = 0.5;
    } else if (remainder == 1) {
        sizeOffset = -0.25;
    } else if (remainder == 3) {
        sizeOffset = 0.25;
    }

    QPolygonF arrow;
    switch (orientation) {
    case ArrowUp:
        arrow = QVector<QPointF>{
            {penOffset, maxExtent - penOffset - sizeOffset}, // left
            {center, minExtent - sizeOffset}, // mid
            {size - penOffset, maxExtent - penOffset - sizeOffset} // right
        };
        break;
    case ArrowDown:
        arrow = QVector<QPointF>{
            {penOffset, minExtent + penOffset + sizeOffset}, // left
            {center, maxExtent + sizeOffset}, // mid
            {size - penOffset, minExtent + penOffset + sizeOffset} // right
        };
        break;
    case ArrowLeft:
        arrow = QVector<QPointF>{
            {maxExtent - penOffset - sizeOffset, penOffset}, // top
            {minExtent - sizeOffset, center}, // mid
            {maxExtent - penOffset - sizeOffset, size - penOffset}, // bottom
        };
        break;
    case ArrowRight:
        arrow = QVector<QPointF>{
            {minExtent + penOffset + sizeOffset, penOffset}, // top
            {maxExtent + sizeOffset, center}, // mid
            {minExtent + penOffset + sizeOffset, size - penOffset}, // bottom
        };
        break;
    default:
        break;
    }

    arrow.translate(rect.x() + (rect.width() - size) / 2.0, rect.y() + (rect.height() - size) / 2.0);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    QPen pen(color, PenWidth::Symbol);
    pen.setCapStyle(Qt::SquareCap);
    pen.setJoinStyle(Qt::MiterJoin);
    painter->setPen(pen);
    painter->drawPolyline(arrow);
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderDisclosureArrow(QPainter *painter, const QRectF &rect, const QColor &color, ArrowOrientation orientation) const
{
    const auto center = rect.center();
    const qreal halfWidth = qMin(4.0, qMin(rect.width(), rect.height()) / 2.0);
    const qreal halfHeight = halfWidth / 2.0;
    QPainterPath path;
    switch (orientation) {
    case ArrowDown:
        path.moveTo(center.x() - halfWidth, center.y() - halfHeight);
        path.lineTo(center.x(), center.y() + halfHeight);
        path.lineTo(center.x() + halfWidth, center.y() - halfHeight);
        break;
    case ArrowLeft:
        path.moveTo(center.x() + halfHeight, center.y() - halfWidth);
        path.lineTo(center.x() - halfHeight, center.y());
        path.lineTo(center.x() + halfHeight, center.y() + halfWidth);
        break;
    case ArrowRight:
        path.moveTo(center.x() - halfHeight, center.y() - halfWidth);
        path.lineTo(center.x() + halfHeight, center.y());
        path.lineTo(center.x() - halfHeight, center.y() + halfWidth);
        break;
    case ArrowUp:
        path.moveTo(center.x() - halfWidth, center.y() + halfHeight);
        path.lineTo(center.x(), center.y() - halfHeight);
        path.lineTo(center.x() + halfWidth, center.y() + halfHeight);
        break;
    case ArrowNone:
        return;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, qMin(2.0, qMax(1.0, halfWidth / 2.0)), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

//______________________________________________________________________________
void Helper::renderDecorationButton(QPainter *painter,
                                    const QRectF &rect,
                                    DecorationButtonType buttonType,
                                    const bool buttonChecked,
                                    const QColor &foregroundColor,
                                    const bool cutOutForeground,
                                    const QColor &backgroundColor,
                                    const QColor &outlineColor,
                                    const QPalette &palette,
                                    const bool rightToLeftDirection) const
{
    painter->save();
    painter->setViewport(rect.toRect());
    painter->setWindow(0, 0, 18, 18);
    painter->setRenderHints(QPainter::Antialiasing);

    // initialize pen
    QPen pen;
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);

    if (backgroundColor.isValid() || outlineColor.isValid()) {
        // render circle or square background
        if (outlineColor.isValid()) {
            painter->setPen(outlineColor);
        } else {
            painter->setPen(Qt::NoPen);
        }

        if (backgroundColor.isValid()) {
            painter->setBrush(backgroundColor);
        } else {
            painter->setBrush(Qt::NoBrush);
        }

        if (decorationConfig()->buttonShape() == InternalSettings::EnumButtonShape::ShapeSmallCircle) {
            if (outlineColor.isValid()) {
                painter->drawEllipse(QRectF(1, 1, 16, 16)); // have to shrink outlined circle otherwise it gets clipped
            } else {
                painter->drawEllipse(QRectF(0, 0, 18, 18));
            }
        } else {
            qreal cornerRadius = 0;
            if (decorationConfig()->buttonShape() == InternalSettings::EnumButtonShape::ShapeSmallRoundedSquare
                || decorationConfig()->buttonShape() == InternalSettings::EnumButtonShape::ShapeFullHeightRoundedRectangle
                || decorationConfig()->buttonShape() == InternalSettings::EnumButtonShape::ShapeIntegratedRoundedRectangle
                || decorationConfig()->buttonShape() == InternalSettings::EnumButtonShape::ShapeIntegratedRoundedRectangleGrouped) {
                if (decorationConfig()->buttonCornerRadius() == InternalSettings::EnumButtonCornerRadius::Custom) {
                    cornerRadius = decorationConfig()->buttonCustomCornerRadius();
                } else {
                    cornerRadius = decorationConfig()->windowCornerRadius();
                }
            }

            if (cornerRadius < 0.4 && decorationConfig()->windowCornerRadius() < 4)
                painter->drawRect(QRectF(2, 2, 14, 14));
            else
                painter->drawRoundedRect(QRectF(2, 2, 14, 14), 20, 20, Qt::RelativeSize);
        }
    }

    if (foregroundColor.isValid()) {
        if (cutOutForeground) {
            // take out the inner part
            painter->setCompositionMode(QPainter::CompositionMode_DestinationOut);
            painter->setBrush(Qt::NoBrush);
            pen.setColor(Qt::black);
        } else {
            painter->setBrush(Qt::NoBrush);
            pen.setColor(foregroundColor);
        }

        QString systemIconNameUnchecked;
        QString systemIconNameChecked;
        QString &systemIconName = buttonChecked ? systemIconNameChecked : systemIconNameUnchecked;

        if (_decorationConfig->buttonIconStyle() == InternalSettings::EnumButtonIconStyle::StyleSystemIconTheme) {
            SystemIconTheme::systemIconNames(buttonType, systemIconNameUnchecked, systemIconNameChecked);
        }

        painter->setPen(pen);

        if (!systemIconName.isEmpty()) {
            painter->setWindow(rect.toRect());
            SystemIconTheme iconRenderer(painter,
                                         rect.width(),
                                         systemIconName,
                                         decorationConfig(),
                                         decorationConfig()->forceColorizeSystemIcons() ? QPalette() : palette);
            iconRenderer.renderIcon();
        } else {
            auto [iconRenderer, localRenderingWidth] = RenderDecorationButtonIcon::factory(decorationConfig(), painter);
            pen = painter->pen();
            pen.setWidthF(PenWidth::Symbol * qMax(1.0, qreal(localRenderingWidth) / rect.width()));
            painter->setPen(pen);

            iconRenderer->setFromKstyle(true);
            iconRenderer->setBoldButtonIcons(false);
            iconRenderer->setForceEvenSquares(true);
            iconRenderer->setLeftButtonGroup(rightToLeftDirection);
            iconRenderer->renderIcon(buttonType, buttonChecked);
        }
    }

    painter->restore();
}

//______________________________________________________________________________
void Helper::renderRoundedRectShadow(QPainter *painter, const QRectF &rect, const QColor &color, qreal radius) const
{
    if (!color.isValid()) {
        return;
    }

    painter->setRenderHint(QPainter::Antialiasing, true);

    qreal adjustment = 0.5 * PenWidth::Shadow; // Translate for the pen
    QRectF shadowRect = rect.adjusted(adjustment, adjustment, -adjustment, adjustment);

    painter->setPen(QPen(color, PenWidth::Shadow));
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(shadowRect, radius, radius);
}

//______________________________________________________________________________
void Helper::renderEllipseShadow(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    if (!color.isValid()) {
        return;
    }

    painter->save();

    // Clipping does not improve performance here

    qreal adjustment = 0.5 * PenWidth::Shadow; // Adjust for the pen

    qreal radius = rect.width() / 2 - adjustment;

    /* The right side is offset by +0.5 for the visible part of the shadow.
     * The other sides are offset by +0.5 or -0.5 because of the pen.
     */
    QRectF shadowRect = rect.adjusted(adjustment, adjustment, adjustment, -adjustment);

    painter->translate(rect.center());
    painter->rotate(45);
    painter->translate(-rect.center());
    painter->setPen(color);
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(shadowRect, radius, radius);

    painter->restore();
}

void Helper::renderViewItemPosition(QPainter *painter,
                                    const QStyleOptionViewItem::ViewItemPosition &pos,
                                    const Qt::LayoutDirection direction,
                                    const QRectF &rect,
                                    const QBrush &bg,
                                    const QColor &outline) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QFlags<Klassy::Side> sides;
    const bool reverse = direction == Qt::RightToLeft;

    switch (pos) {
    case QStyleOptionViewItem::Invalid:
        painter->setBrush(bg);
        painter->setPen(outline);
        painter->drawRect(rect);
        painter->restore();
        return;
    case QStyleOptionViewItem::Beginning:
        painter->setClipping(true);
        painter->setClipRect(rect);
        sides = SideTop | SideBottom | (reverse ? SideRight : SideLeft);
        break;
    case QStyleOptionViewItem::Middle:;
        sides = SideTop | SideBottom;
        break;
    case QStyleOptionViewItem::End:
        painter->setClipping(true);
        painter->setClipRect(rect);
        sides = SideTop | SideBottom | (reverse ? SideLeft : SideRight);
        break;
    case QStyleOptionViewItem::OnlyOne:
        sides = SideTop | SideBottom | SideLeft | SideRight;
        break;
    }
    renderFocusRect(painter, rect, bg, outline, sides);
    painter->restore();
}

//______________________________________________________________________________
bool Helper::isX11()
{
    static const bool s_isX11 = KWindowSystem::isPlatformX11();
    return s_isX11;
}

//______________________________________________________________________________
bool Helper::isWayland()
{
    static const bool s_isWayland = KWindowSystem::isPlatformWayland();
    return s_isWayland;
}

//______________________________________________________________________________
QRectF Helper::strokedRect(const QRectF &rect, const qreal penWidth) const
{
    /* With a pen stroke width of 1, the rectangle should have each of its
     * sides moved inwards by half a pixel. This allows the stroke to be
     * pixel perfect instead of blurry from sitting between pixels and
     * prevents the rectangle with a stroke from becoming larger than the
     * original size of the rectangle.
     */
    qreal adjustment = 0.5 * penWidth;
    return rect.adjusted(adjustment, adjustment, -adjustment, -adjustment);
}

QMargins Helper::itemViewItemMargins(const QStyleOptionViewItem *option) const
{
    QMargins margins(Metrics::ItemView_ItemMarginLeft, Metrics::ItemView_ItemMarginTop, Metrics::ItemView_ItemMarginRight, Metrics::ItemView_ItemMarginBottom);
    if (!option) {
        return margins;
    }

    const QFrame *frame = qobject_cast<const QFrame *>(option->widget);
    const QAbstractItemView *abstractItemView = qobject_cast<const QAbstractItemView *>(option->widget);

    const bool isFirst = option->index.row() == 0;
    const bool hasFrame = frame && frame->frameShape() == QFrame::StyledPanel;
    const bool reverse = option->direction == Qt::RightToLeft;

    if (isFirst) {
        margins.setTop(Metrics::ItemView_FirstItemTopMarginHeight);
    }

    // Klassy frame has one extra white pixel
    if (hasFrame) {
        margins -= {1, isFirst ? 1 : 0, 1, 0};
    }

    // If a treeview wants to show the highlight separate for each column, always draw rounded borders
    // if (tree && !tree->allColumnsShowFocus()) {
    if (abstractItemView && abstractItemView->selectionBehavior() != QAbstractItemView::SelectRows) {
        return margins;
    }

    if ((reverse && option->viewItemPosition == QStyleOptionViewItem::End) || (!reverse && option->viewItemPosition == QStyleOptionViewItem::Beginning)
        || option->viewItemPosition == QStyleOptionViewItem::Middle) {
        margins.setRight(0);
    }
    if ((reverse && option->viewItemPosition == QStyleOptionViewItem::Beginning) || (!reverse && option->viewItemPosition == QStyleOptionViewItem::End)
        || option->viewItemPosition == QStyleOptionViewItem::Middle) {
        margins.setLeft(0);
    }

    return margins;
}

//______________________________________________________________________________
QPainterPath Helper::roundedPath(const QRectF &rect, Corners corners, qreal radius) const
{
    QPainterPath path;

    // simple cases
    if (corners == 0) {
        path.addRect(rect);
        return path;
    }

    if (corners == AllCorners) {
        path.addRoundedRect(rect, radius, radius);
        return path;
    }

    const QSizeF cornerSize(2 * radius, 2 * radius);

    // rotate counterclockwise
    // top left corner
    if (corners & CornerTopLeft) {
        path.moveTo(rect.topLeft() + QPointF(radius, 0));
        path.arcTo(QRectF(rect.topLeft(), cornerSize), 90, 90);

    } else {
        path.moveTo(rect.topLeft());
    }

    // bottom left corner
    if (corners & CornerBottomLeft) {
        path.lineTo(rect.bottomLeft() - QPointF(0, radius));
        path.arcTo(QRectF(rect.bottomLeft() - QPointF(0, 2 * radius), cornerSize), 180, 90);

    } else {
        path.lineTo(rect.bottomLeft());
    }

    // bottom right corner
    if (corners & CornerBottomRight) {
        path.lineTo(rect.bottomRight() - QPointF(radius, 0));
        path.arcTo(QRectF(rect.bottomRight() - QPointF(2 * radius, 2 * radius), cornerSize), 270, 90);

    } else {
        path.lineTo(rect.bottomRight());
    }

    // top right corner
    if (corners & CornerTopRight) {
        path.lineTo(rect.topRight() + QPointF(0, radius));
        path.arcTo(QRectF(rect.topRight() - QPointF(2 * radius, 0), cornerSize), 0, 90);

    } else {
        path.lineTo(rect.topRight());
    }

    path.closeSubpath();
    return path;
}

//________________________________________________________________________________________________________
bool Helper::compositingActive() const
{
    if (isX11()) {
#if __has_include(<KX11Extras>)
        return KX11Extras::compositingActive();
#endif
    }

    return true;
}

//____________________________________________________________________
bool Helper::hasAlphaChannel(const QWidget *widget) const
{
    return compositingActive() && widget && widget->testAttribute(Qt::WA_TranslucentBackground);
}

//______________________________________________________________________________________

QPixmap Helper::coloredIcon(const QIcon &icon, const QPalette &palette, const QSize &size, qreal devicePixelRatio, QIcon::Mode mode, QIcon::State state)
{
    QIcon renderedIcon = icon;
    if (AdwaitaMetrics::isAdwaitaMode() && icon.name().endsWith(QLatin1String("-symbolic"))) {
        const QPalette::ColorGroup colorGroup = mode == QIcon::Disabled ? QPalette::Disabled : palette.currentColorGroup();
        renderedIcon = KDE::icon(icon.name(), KIconColors(palette.color(colorGroup, QPalette::WindowText)));
    }

    const QPalette activePalette = KIconLoader::global()->customPalette();
    const bool changePalette = activePalette != palette;
    if (changePalette) {
        KIconLoader::global()->setCustomPalette(palette);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPixmap pixmap = renderedIcon.pixmap(size, devicePixelRatio, mode, state);
#else
    Q_UNUSED(devicePixelRatio);
    const QPixmap pixmap = renderedIcon.pixmap(size, mode, state);
#endif
    if (changePalette) {
        if (activePalette == QPalette()) {
            KIconLoader::global()->resetPalette();
        } else {
            KIconLoader::global()->setCustomPalette(activePalette);
        }
    }
    return pixmap;
}

bool Helper::shouldDrawToolsArea(const QWidget *widget) const
{
    if (!widget) {
        return false;
    }

    // commented out was the Breeze logic. For Klassy as we can set the borders to titlebar colour to avoid any such visual glitches
    /*
    static bool isAuto = false;
    static QString borderSize;
    if (!_cachedAutoValid) {
        KConfigGroup kdecorationGroup(_kwinConfig->group(QStringLiteral("org.kde.kdecoration3")));
        isAuto = kdecorationGroup.readEntry("BorderSizeAuto", true);
        borderSize = kdecorationGroup.readEntry("BorderSize", "Normal");
        _cachedAutoValid = true;
    }
    if (isAuto) {
        auto window = widget->window();
        if (qobject_cast<const QDialog *>(widget)) {
            return true;
        }
        if (window) {
            auto handle = window->windowHandle();
            if (handle) {
                auto toolbar = qobject_cast<const QToolBar *>(widget);
                if (toolbar) {
                    if (toolbar->isFloating()) {
                        return false;
                    }
                }
                return true;
            }
        } else {
            return false;
        }
    }
    if (borderSize != "None" && borderSize != "NoSides") {
        return false;
    }*/
    return true;
}

Qt::Edges Helper::menuSeamlessEdges(const QWidget *widget)
{
    if (widget) {
        auto edges = widget->property(PropertyNames::menuSeamlessEdges).value<Qt::Edges>();
        // Fallback to older property
        if (edges == Qt::Edges() && widget->property(PropertyNames::isTopMenu).toBool()) {
            edges = Qt::TopEdge;
        }
        return edges;
    }
    return Qt::Edges();
}

qreal Helper::devicePixelRatio(QPainter *painter) const
{
    return painter->device() ? painter->device()->devicePixelRatioF() : qApp->devicePixelRatio();
}
}
