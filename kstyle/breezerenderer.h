/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "breezeanimationdata.h"
#include "breezemetrics.h"
#include "breezesettings.h"
#include "breezestyle.h"
#include "breezestyletypes.h"
#include "config-breeze.h"

#include <KSharedConfig>
#include <KStatefulBrush>

#include <QIcon>
#include <QPainterPath>
#include <QScrollBar>
#include <QStyleOptionViewItem>
#include <QToolBar>
#include <QWidget>
#include <qpainter.h>

class QSlider;
class QStyleOptionSlider;

namespace Big
{

//* A button frame's state, as the style found the button.
struct ButtonFrameState {
    bool enabled = true;
    bool visualFocus = false;
    bool hovered = false;
    bool down = false;
    bool checked = false;
    bool flat = false;
    bool defaultButton = false;
    bool isActiveWindow = true;
    bool roundButton = false;
    bool squareButton = false;
    bool linkedLeft = false;
    bool linkedRight = false;
    bool compactToolBarButton = false;
    //* a flat button of a toolbar or a location bar, which the tonal and
    //* moulded looks face at rest as GTK faces a header bar's
    bool toolBarButton = false;
    //* a destructive answer's hue, laid over its plane as BigStyle tints it
    //* for GTK; invalid for libadwaita's opaque fill
    QColor destructiveTint;
};

//* A tab's state, as the style found the tab.
struct TabState {
    bool enabled = true;
    bool visualFocus = false;
    bool hovered = false;
    bool down = false;
    bool selected = false;
    bool documentMode = false;
    bool north = false;
    bool south = false;
    bool isFirst = false;
    bool isRightOfSelected = false;
    bool reverseLayout = false;
};

//* Text and marks on an accent fill. HighlightedText is chosen for Highlight,
//* so on another accent it stays only where it can still be read; otherwise
//* black or white, whichever reads better.
QColor accentForeground(const QPalette &palette, QPalette::ColorGroup group);

//* The style's colours and the painting of its controls, shared by the
//* style and its shadow, blur and tools area parts.
class Renderer : public QObject
{
    Q_OBJECT

public:
    //* constructor
    explicit Renderer(KSharedConfig::Ptr);

    //* destructor
    virtual ~Renderer()
    {
    }

    //* load configuration
    virtual void loadConfig();

    //* pointer to shared config
    KSharedConfig::Ptr config() const;

    //* pointer to kdecoration config
    QSharedPointer<InternalSettings> decorationConfig() const;

    KSharedConfigPtr colorSchemeConfig() const;

    //* The scheme BigStyle writes for high contrast while it is on and written; empty otherwise.
    QString contrastSchemePath() const;

    //* add alpha channel multiplier to color
    QColor alphaColor(QColor color, qreal alpha) const;

    //* light sweep and fold of a toolbar that spans its window
    void renderDepthShelf(QPainter *painter, const QRectF &rect) const;

    //* mouse over color
    QColor hoverColor(const QPalette &palette) const
    {
        return _viewHoverBrush.brush(palette).color();
    }

    //* focus color: the accent, as libadwaita's, not the scheme's focus decoration
    QColor focusColor(const QPalette &palette) const
    {
        return palette.color(AccentRole);
    }

    //* neutral text color
    QColor neutralText(const QPalette &palette) const
    {
        return _viewNeutralTextBrush.brush(palette).color();
    }

    //* A popover's edge: a dark line on a light surface; on a dark one, where a
    //* dark line disappears against the window, a faint light one, as libadwaita
    //* draws dark popovers.
    QColor popoverOutline(const QPalette &palette) const;

    //* shadow
    QColor shadowColor(const QPalette &palette, qreal opacity = 0.125) const
    {
        const QColor paletteColors[] = {
            palette.color(QPalette::Shadow),
            palette.color(QPalette::Dark),
            palette.color(QPalette::WindowText),
            palette.color(QPalette::Text),
            palette.color(QPalette::ButtonText),
        };
        QColor darkestColor = paletteColors[0];
        for (const QColor &color : paletteColors) {
            if (color.lightnessF() < darkestColor.lightnessF()) {
                darkestColor = color;
            }
        }
        return alphaColor(darkestColor, opacity);
    }

    //* the title bar's colour, its alpha the bar's opacity
    const QColor &titleBarColor(bool active) const
    {
        return active ? _activeTitleBarColor : _inactiveTitleBarColor;
    }

    //* the title bar's text colour
    const QColor &titleBarTextColor(bool active) const
    {
        return active ? _activeTitleBarTextColor : _inactiveTitleBarTextColor;
    }

    //* the scheme's sidebar plane: its alternate window background
    const QColor &sidebarColor(bool active) const
    {
        return active ? _activeSidebarColor : _inactiveSidebarColor;
    }

    qreal frameIntensityBias() const
    {
        return _contrastBias;
    }

    //* frame outline color, using animations
    QColor frameOutlineColor(const QPalette &,
                             bool mouseOver = false,
                             bool hasFocus = false,
                             qreal opacity = AnimationData::OpacityInvalid,
                             AnimationMode = AnimationNone) const;

    //* frame background color
    QColor frameBackgroundColor(const QPalette &palette) const
    {
        return frameBackgroundColor(palette, palette.currentColorGroup());
    }

    //* frame background color
    QColor frameBackgroundColor(const QPalette &, QPalette::ColorGroup) const;

    //* arrow outline color
    QColor arrowColor(const QPalette &, QPalette::ColorGroup, QPalette::ColorRole) const;

    //* arrow outline color
    QColor arrowColor(const QPalette &palette, QPalette::ColorRole role) const
    {
        return arrowColor(palette, palette.currentColorGroup(), role);
    }

    //* arrow outline color, using animations
    QColor arrowColor(const QPalette &, bool mouseOver, bool hasFocus, qreal opacity = AnimationData::OpacityInvalid, AnimationMode = AnimationNone) const;

    //* separator color
    QColor separatorColor(const QPalette &) const;

    //@}

    //*@name rendering utilities
    //@{

    //* focus rect
    void renderFocusRect(QPainter *, const QRectF &, const QBrush &, const QColor &outline = QColor(), Sides = {}, qreal radiusOverride = -1) const;

    //* focus line
    void renderFocusLine(QPainter *, const QRectF &, const QColor &) const;

    //* the ring keyboard focus draws just inside a control's rect, at the given opacity
    void renderFocusRing(QPainter *, const QRectF &, const QPalette &, qreal opacity, qreal radius) const;

    //* generic frame
    void renderFrame(QPainter *, const QRectF &, const QColor &color, const QColor &outline = QColor(), qreal radius = -1) const;

    //* generic frame, with separators only on the side
    void renderFrameWithSides(QPainter *, const QRectF &, const QColor &color, Qt::Edges edges, const QColor &outline = QColor()) const;

    //* side panel frame
    void renderSidePanelFrame(QPainter *, const QRectF &, const QColor &outline, Side) const;

    //* menu frame
    void renderMenuFrame(QPainter *,
                         const QRectF &,
                         const QColor &color,
                         const QColor &outline,
                         bool roundCorners = true,
                         Qt::Edges seamlessEdges = Qt::Edges(),
                         qreal radiusOverride = -1) const;

    QRegion menuFrameRegion(const QMenu *widget);

    //* button frame
    void renderButtonFrame(QPainter *painter,
                           const QRectF &rect,
                           const QPalette &palette,
                           const ButtonFrameState &stateProperties,
                           qreal bgAnimation = AnimationData::OpacityInvalid,
                           qreal penAnimation = AnimationData::OpacityInvalid,
                           qreal focusAnimation = AnimationData::OpacityInvalid) const;

    //* elevated relief, as AdwaitaMetrics::depthRecipe() describes it; strength
    //* below 1 mutes it for disabled and inactive controls
    //* an entry's field: the surface under it, its fill and its focus ring, and its well under depth
    void renderEntryFrame(QPainter *, const QRectF &, const QColor &surface, const QColor &background, const QPen &outline, bool enabled) const;
    void renderDepthCast(QPainter *, const QRectF &, Corners, qreal radius, qreal strength = 1.0) const;
    void renderDepthRaised(QPainter *, const QRectF &, Corners, qreal radius, bool ring, qreal strength = 1.0) const;
    void renderDepthInset(QPainter *, const QRectF &, Corners, qreal radius, bool pressed, qreal strength = 1.0) const;
    void renderDepthRing(QPainter *, const QRectF &, Corners, qreal radius, qreal alpha) const;
    //* the moulded relief: shadows thrown around a raised face, carved into a pressed one
    void renderDepthMould(QPainter *, const QRectF &, Corners, qreal radius, AdwaitaMetrics::Mould, qreal strength = 1.0) const;
    void renderDepthCarve(QPainter *, const QRectF &, Corners, qreal radius, AdwaitaMetrics::Mould, qreal strength = 1.0) const;

    //* a card of the floating or layers layout, AdwaitaMetrics::layoutRecipe():
    //* corners in outer are round to the layout's radius, the others to its
    //* inner one; a floating card lies over the content in layers. replace
    //* puts the fill in place of what lies under it, for a translucent window.
    void renderLayoutCard(QPainter *, const QRectF &, Corners outer, const QColor &fill, bool floating, bool replace) const;

    //* tab widget frame
    void renderTabWidgetFrame(QPainter *, const QRectF &, const QColor &color, const QColor &outline, Corners) const;

    //* selection frame
    void renderSelection(QPainter *, const QRectF &, const QColor &, qreal radiusOverride = -1) const;

    //* separator
    void renderSeparator(QPainter *, const QRectF &, const QColor &, bool vertical = false) const;

    //* checkbox
    void renderCheckBoxBackground(QPainter *,
                                  const QRectF &,
                                  const QPalette &palette,
                                  CheckBoxState state,
                                  bool mouseOver,
                                  bool neutalHighlight,
                                  bool sunken,
                                  qreal animation = AnimationData::OpacityInvalid) const;

    //* checkbox
    void renderCheckBox(QPainter *,
                        const QRectF &,
                        const QPalette &palette,
                        CheckBoxState state,
                        CheckBoxState target,
                        qreal animation = AnimationData::OpacityInvalid) const;

    //* radio button
    void renderRadioButtonBackground(QPainter *,
                                     const QRectF &,
                                     const QPalette &palette,
                                     RadioButtonState state,
                                     bool mouseOver,
                                     bool neutalHighlight,
                                     bool sunken,
                                     qreal animation = AnimationData::OpacityInvalid) const;

    //* radio button
    void renderRadioButton(QPainter *, const QRectF &, const QPalette &palette, RadioButtonState state, qreal animation = AnimationData::OpacityInvalid) const;

    //* the trough of a slider or progress bar, or the part of it filled
    void renderTrough(QPainter *, const QRectF &, const QColor &color) const;

    //* reimplementation of protected method
    void initSliderStyleOption(const QSlider *, QStyleOptionSlider *) const;

    //* slider focus frame
    QRectF pathForSliderHandleFocusFrame(QPainterPath &, const QRectF &, int hmargin, int vmargin) const;

    //* slider handle
    void renderSliderHandle(QPainter *, const QRectF &, const QColor &, const QColor &outline, const QColor &shadow, bool sunken) const;

    //* dial groove
    void renderDialGroove(QPainter *, const QRectF &, const QColor &fg, qreal first, qreal last) const;

    //* progress bar contents (animated)
    void renderProgressBarBusyContents(QPainter *painter,
                                       const QRectF &rect,
                                       const QColor &first,
                                       const QColor &second,
                                       bool horizontal,
                                       bool reverse,
                                       int progress) const;

    //* scrollbar groove
    void renderScrollBarGroove(QPainter *painter, const QRectF &rect, const QColor &color) const;

    //* scrollbar handle
    void renderScrollBarHandle(QPainter *, const QRectF &, const QColor &fg) const;

    //* separator between scrollbar and contents
    void renderScrollBarBorder(QPainter *, const QRectF &, const QColor &) const;

    //* tabbar tab
    void renderTabBarTab(QPainter *,
                         const QRectF &,
                         const QPalette &palette,
                         const TabState &stateProperties,
                         Corners corners,
                         qreal hoverAnimation,
                         qreal pressedAnimation,
                         qreal focusAnimation) const;
    // TODO(janet): document should be set based on whether or not we consider the
    // tab user-editable, but Qt apps often misuse or don't use documentMode property
    // so we're currently just always setting it to true for now
    qreal devicePixelRatio(QPainter *) const;

    //* generic arrow
    void renderArrow(QPainter *, const QRectF &, const QColor &, ArrowOrientation) const;
    void renderDisclosureArrow(QPainter *, const QRectF &, const QColor &, ArrowOrientation) const;

    //* generic shadow for ellipses
    void renderEllipseShadow(QPainter *, const QRectF &, const QColor &) const;

    void renderViewItemPosition(QPainter *painter,
                                const QStyleOptionViewItem::ViewItemPosition &pos,
                                const Qt::LayoutDirection direction,
                                const QRectF &rect,
                                const QBrush &bg,
                                const QColor &outline) const;

    //@}

    //*@name compositing utilities
    //@{

    //* true if style was compiled for and is running on X11
    static bool isX11();

    //* true if running on platform Wayland
    static bool isWayland();

    //* returns true if compositing is active
    bool compositingActive() const;

    //* returns true if a given widget supports alpha channel
    bool hasAlphaChannel(const QWidget *) const;

    //@}

    //* frame radius
    qreal frameRadius(const int penWidth = PenWidth::NoPen, const qreal bias = 0) const
    {
        return qMax(AdwaitaMetrics::frameRadius() - (0.5 * penWidth) + bias, 0.0);
    }

    //* frame radius with new pen width
    constexpr qreal frameRadiusForNewPenWidth(const qreal oldRadius, const int penWidth) const
    {
        return qMax(oldRadius - (0.5 * penWidth), 0.0);
    }

    //* return a QRectF with the appropriate size for a rectangle with a pen stroke
    QRectF strokedRect(const QRectF &rect, const qreal penWidth = PenWidth::Frame) const;

    //* return a QRectF with the appropriate size for a rectangle with a shadow around it
    QRectF shadowedRect(const QRectF &rect, const qreal shadowSize = PenWidth::Shadow) const
    {
        return rect.adjusted(shadowSize, shadowSize, -shadowSize, -shadowSize);
    }

    QMargins itemViewItemMargins(const QStyleOptionViewItem *option) const;

    QPixmap coloredIcon(const QIcon &icon,
                        const QPalette &palette,
                        const QSize &size,
                        qreal devicePixelRatio,
                        QIcon::Mode mode = QIcon::Normal,
                        QIcon::State state = QIcon::Off);

    static Qt::Edges menuSeamlessEdges(const QWidget *);

    //* the ring of a check box or radio mark, and the edge of a slider knob;
    //* under high contrast no state's is weaker than the rest's
    QColor markRingColor(const QPalette &, bool on, bool mouseOver, bool neutralHighlight, bool sunken) const;

protected:
    //* return rounded path in a given rect, with only selected corners rounded, and for a given radius
    QPainterPath roundedPath(const QRectF &, Corners, qreal) const;

    void paintInsetShadow(QPainter *, const QRectF &, Corners, qreal radius, QPointF offset, int blur, const QColor &) const;
    void paintCast(QPainter *, const QRectF &, Corners, qreal radius, int offset, int blur, int spread, const QColor &) const;

private:
    //* the relief, painted; the render* functions draw it from a cache
    void paintDepthCast(QPainter *, const QRectF &, Corners, qreal radius, qreal strength) const;
    void paintDepthRaised(QPainter *, const QRectF &, Corners, qreal radius, bool ring, qreal strength) const;
    void paintDepthInset(QPainter *, const QRectF &, Corners, qreal radius, bool pressed, qreal strength) const;
    void paintDepthMould(QPainter *, const QRectF &, Corners, qreal radius, AdwaitaMetrics::Mould, qreal strength) const;
    void paintDepthCarve(QPainter *, const QRectF &, Corners, qreal radius, AdwaitaMetrics::Mould, qreal strength) const;
    //* a rounded rect's fill and outline, from the cache when both are plain
    void paintRoundedFrame(QPainter *, const QRectF &, Corners, qreal radius, const QBrush &fill, const QPen &outline) const;
    template<typename Paint>
    void paintCached(QPainter *, const QRectF &rect, qreal radius, int pad, const QString &key, Paint paint) const;

    //* changes with the configuration, so cached shapes from before are not reused
    int _cacheGeneration = 0;

    //* configuration
    KSharedConfig::Ptr _config;

    //* KWin configuration
    KSharedConfigPtr _colorSchemeConfig;

    //* decoration configuration
    QSharedPointer<InternalSettings> _decorationConfig;

    //*@name brushes
    //@{
    KStatefulBrush _viewHoverBrush;
    KStatefulBrush _viewNeutralTextBrush;
    //@}

    //*@name windeco colors
    //@{
    QColor _activeTitleBarColor;
    QColor _inactiveTitleBarColor;
    QColor _activeTitleBarTextColor;
    QColor _inactiveTitleBarTextColor;
    QColor _activeSidebarColor;
    QColor _inactiveSidebarColor;
    //@}

    qreal _contrastBias;
};

}
