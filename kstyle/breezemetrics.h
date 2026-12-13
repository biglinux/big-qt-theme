/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2020 Noah Davis <noahadvs@gmail.com>
 * SPDX-FileCopyrightText: 2021-2025 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "breezesettings.h"
#include "breezestyleconfigdata.h"
#include <KWindowEffects>

#include <QColor>
#include <QMarginsF>
#include <QPalette>
#include <QSize>

#include <algorithm>

namespace Big
{

//* The palette role controls are filled with; Qt 5 has no Accent and keeps it in Highlight.
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
constexpr QPalette::ColorRole AccentRole = QPalette::Accent;
#else
constexpr QPalette::ColorRole AccentRole = QPalette::Highlight;
#endif

namespace AdwaitaMetrics
{
static constexpr qreal HoverOverlayAlpha = 0.07;
static constexpr qreal PressedOverlayAlpha = 0.16;
static constexpr qreal SelectedOverlayAlpha = 0.10;
static constexpr qreal SelectedHoverOverlayAlpha = 0.13;
static constexpr qreal SelectedPressedOverlayAlpha = 0.19;
static constexpr qreal ViewHoverOverlayAlpha = 0.04;
static constexpr qreal ViewPressedOverlayAlpha = 0.08;
static constexpr qreal BoxedRowHoverOverlayAlpha = 0.03;
static constexpr qreal ViewSelectedOverlayAlpha = 0.25;
static constexpr qreal ViewSelectedHoverOverlayAlpha = 0.32;
static constexpr qreal ViewSelectedPressedOverlayAlpha = 0.39;
static constexpr qreal DimmerOpacity = 0.30;
static constexpr qreal SubtitleFontScale = 5.0 / 6.0;
// A point larger at the usual 10 pt, as Breeze titles a flat group box.
static constexpr qreal GroupBoxTitleFontScale = 1.1;
static constexpr int AnimationDuration = 200;
static constexpr int ToolButtonPopupDelay = 250;
static constexpr int ToolTipWakeUpDelay = 350;
static constexpr int ToolTipFallAsleepDelay = 0;
static constexpr qreal DocumentTabAnimationDurationRatio = 0.75;
static constexpr qreal TroughOverlayAlpha = 0.15;
static constexpr qreal TroughHoverOverlayAlpha = 0.20;
static constexpr qreal TroughPressedOverlayAlpha = 0.25;
// The edge is all that shows an unchecked box or radio, so it takes WCAG's
// 3:1 for controls in light and dark schemes; Adwaita's trough tone gives 1.3:1.
static constexpr qreal MarkRingAlpha = 0.55;
static constexpr qreal MarkRingHoverAlpha = 0.60;
static constexpr qreal MarkRingPressedAlpha = 0.65;
static constexpr qreal SliderSurfaceMix = 0.80;
static constexpr qreal SliderShadowAlpha = 0.20;
static constexpr qreal DisabledOpacity = 0.50;
static constexpr qreal StrongDisabledOpacity = 0.30;

//* The opacity a disabled button is painted at; a flat one at rest fades further.
constexpr qreal disabledOpacity(bool flat, bool checked)
{
    return flat && !checked ? StrongDisabledOpacity : DisabledOpacity;
}

static constexpr qreal ToolTipBackgroundAlpha = 0.80;
static constexpr qreal ToolTipBorderAlpha = 0.10;
static constexpr qreal PopoverBorderAlpha = 0.14;
static constexpr qreal DarkPopoverEdgeAlpha = 0.10;
// libadwaita's destructive_bg_color, light and dark, under white labels.
static constexpr QRgb DestructiveLight = 0xe01b24;
static constexpr QRgb DestructiveDark = 0xc01c28;
// BigStyle's destructive tint over the plane, at rest, hovered and pressed
// (DESTRUCTIVE_TINTS), whose label it measured on those fills.
static constexpr qreal DestructiveTint = 0.15;
static constexpr qreal DestructiveHoverTint = 0.22;
static constexpr qreal DestructivePressedTint = 0.30;
static constexpr qreal BorderAlpha = 0.15;
static constexpr qreal SplitterSeparatorAlpha = 0.06;
static constexpr qreal TabCloseRestingAlpha = 0.70;
static constexpr qreal TreeExpanderOpacity = 0.70;
static constexpr qreal TextSelectionAlpha = 0.30;
static constexpr qreal TextSelectionInactiveAlpha = 0.10;
static constexpr qreal CalendarOtherMonthTextAlpha = 0.30;
// An entry's icon, and its side widget's margin: Qt's widget is 6 px wider
// than the icon, so the icon sits at the entry's 9 px padding (_entries.scss).
static constexpr int EntryIconSize = 16;
static constexpr int EntryIconMargin = 6;
static constexpr qreal EntryIconOpacity = 0.70;
static constexpr qreal EntryIconPressedOpacity = 0.80;
static constexpr qreal EntryFillMix = 0.10;
static constexpr qreal SpinButtonSeparatorAlpha = 0.10;
static constexpr int FocusOutlineWidth = 2;
static constexpr qreal ButtonFillMix = 0.10;
static constexpr qreal ButtonBorderAlpha = 0.08;
//* Under high contrast, libadwaita's weights: secondary text at nine tenths
//* and a caret twice the stock width; edges take BigStyle's weight.
static constexpr qreal HighContrastDimOpacity = 0.9;
static constexpr int HighContrastCaretWidth = 2;
static constexpr qreal CardBorderAlpha = 0.08;
static constexpr qreal ButtonHoverMix = 0.15;
static constexpr qreal ButtonPressedMix = 0.30;
static constexpr qreal ButtonCheckedMix = 0.30;
static constexpr qreal ButtonCheckedHoverMix = 0.35;
static constexpr qreal ButtonCheckedPressedMix = 0.40;
static constexpr qreal TabSelectedMix = ButtonFillMix;
// A tonal button's label mixed into its opaque face.
static constexpr qreal TonalHoverMix = 0.06;
static constexpr qreal TonalPressedMix = 0.12;
// A QStyle cannot paint outside the rectangle it is given, so a raised face
// shrinks inside its widget to leave room for the cast below it.
static constexpr qreal DepthShadowHorizontalInset = 2.0;
static constexpr qreal DepthShadowTopInset = 2.0;
static constexpr qreal DepthShadowBottomInset = 5.0;
// How far a toolbar's light falls before it is just its plane.
static constexpr int DepthSweepReach = 44;
static constexpr int DepthButtonHeight = 36;
// A toolbar's moulded buttons keep the toolbar's height: their mould is at
// most this short, so their face loses a pixel of height to it.
static constexpr int ToolBarMouldOffset = 2;
static constexpr int ToolBarMouldBlur = 4;
static constexpr qreal DocumentTabSelectedMix = SelectedOverlayAlpha;
static constexpr qreal ScrollBarGrooveAlpha = 0.10;
// The handle shows where the view stands: at rest it is thin but reads at
// WCAG's 3:1 for controls; Adwaita's 0.12 gives 1.3:1.
static constexpr qreal ScrollBarHandleAlpha = 0.50;
static constexpr qreal ScrollBarHandleHoverAlpha = 0.60;
static constexpr qreal ScrollBarHandlePressedAlpha = 0.70;
static constexpr int ControlHeight = 32;
static constexpr int SpinButtonExtent = 28;
static constexpr int SpinButtonDiameter = 26;
static constexpr int ToolButtonExtent = 32;
static constexpr int CompactToolButtonExtent = 36;
static constexpr qreal CompactToolButtonRadius = 6;
static constexpr int ToolButtonInlineArrowSize = 4;
static constexpr int CompactToolButtonInlineArrowEndPadding = 6;
static constexpr qreal ToolButtonInlineArrowOpacity = 0.55;
static constexpr int UrlNavigatorToggleArrowSize = 6;
static constexpr int DockTitleButtonMargin = 14;
static constexpr int MenuItemHeight = 28;
static constexpr int CompactMenuItemHeight = 26;
static constexpr int MenuMargin = 4;
static constexpr int CompactMenuMargin = 2;
static constexpr int CompactMenuVerticalMargin = 12;
static constexpr int MenuPadding = 12;
static constexpr int CompactMenuPadding = 12;
static constexpr int CompactMenuSeparatorHeight = 8;
static constexpr int CompactMenuSelectionHorizontalInset = 6;
static constexpr int CompactMenuPopoverRadius = 10;
static constexpr int MenuIndicatorSize = 14;
static constexpr int MenuArrowSize = 16;
static constexpr int MenuAcceleratorSpacing = 12;
static constexpr int PopoverMinimumWidth = 120;
static constexpr int ToolTipFrameWidth = 5;
static constexpr int TabHeight = 36;
static constexpr int TabPadding = 4;
static constexpr int TabHorizontalPadding = 12;
static constexpr int TabIconTextSpacing = 2;
static constexpr int TabCloseButtonExtent = 24;
static constexpr int TabIconOpticalOffset = 1;
static constexpr int ItemViewHeight = 30;
static constexpr int NavigationSidebarItemHeight = 32;
static constexpr int NavigationSidebarGutter = 6;
static constexpr int CompactNavigationSidebarItemHeight = 28;
static constexpr int SliderGrooveThickness = 4;
static constexpr int SelectionHorizontalInset = 4;
static constexpr int SelectionVerticalInset = 2;
static constexpr int NavigationSidebarHorizontalInset = 0;
//* The accent bar on a sidebar's current row, as BigStyle draws it in GTK.
static constexpr int SidebarCurrentBarWidth = 4;
static constexpr int NavigationSidebarVerticalInset = 1;
static constexpr int CompactNavigationSidebarVerticalInset = 0;
static constexpr qreal CompactNavigationSidebarSelectionRadius = 4;
static constexpr qreal CompactNavigationSidebarSelectedOverlayAlpha = 0.12;
static constexpr int CalendarDayInset = 3;
static constexpr int CalendarTodayMarkerHeight = 2;
static constexpr int TreeExpanderSize = 16;
static constexpr int DisclosureArrowSize = 16;
static constexpr int DisclosureRadius = 6;
// A card of the floating layout casts CSS `0 1px 3px`; the layered sidebar
// casts `2px 3px 12px` and keeps room for it toward the content.
static constexpr qreal LayoutShadowAlpha = 0.12;
static constexpr int LayoutCastX = 2;
static constexpr int LayoutCastY = 3;
static constexpr int LayoutCastBlur = 12;
static constexpr int LayoutCastReach = LayoutCastX + LayoutCastBlur / 2;
// The layered sidebar's inner ring of light.
static constexpr qreal LayoutRingLightAlpha = 0.70;
static constexpr qreal LayoutRingDarkAlpha = 0.07;
static constexpr int ToolBarSpacing = 2;
// A raised button's cast reaches past its face; closer, one chip's shadow
// lands under the next and the row reads as one block.
static constexpr int RaisedToolBarSpacing = 12;
static constexpr int CompactToolBarMargin = 0;
static constexpr int CompactToolBarSpacing = 0;
static constexpr int CompactMenuBarItemVerticalPadding = 1;
static constexpr int ActionRowHorizontalPadding = 12;
static constexpr int ActionRowItemSpacing = 6;

//* Copies of the configuration this header exposes, refreshed whenever the
//* style loads its configuration. Plain values stay readable during static
//* destruction, when Qt still delivers events and StyleConfigData may be gone.
inline bool &adwaitaCompactModeCache()
{
    static bool value = false;
    return value;
}

inline bool &depthCache()
{
    static bool value = false;
    return value;
}

inline bool &tonalButtonsCache()
{
    static bool value = false;
    return value;
}

//* High contrast as the settings portal reports it, which the style follows.
inline bool &highContrastCache()
{
    static bool value = false;
    return value;
}

//* Whether the compositor blurs behind a window (refreshBlurAvailability()).
inline bool &blurAvailableCache()
{
    static bool value = false;
    return value;
}

//* Reads whether the compositor blurs behind windows; true when that changed.
//* A compositor may say so only after its first events reach the program.
inline bool refreshBlurAvailability()
{
    const bool available = KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
    const bool changed = available != blurAvailableCache();
    blurAvailableCache() = available;
    return changed;
}

//* The elevated relief, opacities in 0-1.
struct DepthRecipe {
    bool edgeLit = false;
    qreal edgeAlpha = 0.42;
    qreal ringAlpha = 0.42;
    qreal highlightAlpha = 0.70;
    qreal shadeAlpha = 0.10;
    qreal castAlpha = 0.14;
    int castOffset = 1;
    int castBlur = 2;
    QColor castTone = Qt::black;
    bool moulded = false;
    qreal mouldLitAlpha = 0;
    QColor wellTone = Qt::transparent;
    qreal faceLit = 0.12;
    qreal faceShade = 0.19;
    qreal glossStop = 0;
    qreal insetHighlightAlpha = 0.55;
    qreal insetShadeAlpha = 0.10;
    qreal sweepLit = 0.21;
    qreal sweepShade = 0.03;
    qreal foldAlpha = 0.29;
};

inline DepthRecipe &depthRecipeCache()
{
    static DepthRecipe value;
    return value;
}

//* How a main window's docked sidebar and its content sit, BigStyle's layout.
struct LayoutRecipe {
    bool cards = false;
    bool layers = false;
    QColor plane;
    QColor view;
    int gap = 6;
    qreal radius = 9;
    qreal innerRadius = 4;
    qreal cast = 0;
};

inline LayoutRecipe &layoutRecipeCache()
{
    static LayoutRecipe value;
    return value;
}

inline qreal &frameRadiusCache()
{
    static qreal value = 9.0;
    return value;
}

inline qreal &windowOpacityCache()
{
    static qreal value = 1.0;
    return value;
}

inline qreal &menuOpacityCache()
{
    static qreal value = 1.0;
    return value;
}

inline qreal &highContrastEdgeCache()
{
    static qreal value = 0.5;
    return value;
}

inline qreal &entryEdgeCache()
{
    static qreal value = 0;
    return value;
}

//* The destructive hue and its label, transparent where BigStyle sets none.
inline std::pair<QColor, QColor> &destructiveTintCache()
{
    static std::pair<QColor, QColor> value;
    return value;
}

//* A scroll bar's sizes, in pixels.
struct ScrollBarSizes {
    int endMargin = 4;
    int extent = 15;
    int minSliderLength = 36;
    //* The handle's width with the pointer over the bar, and at rest.
    int handleWidth = 8;
    int restingHandleWidth = 3;
};

inline ScrollBarSizes &scrollBarSizesCache()
{
    static ScrollBarSizes value;
    return value;
}

inline void refreshConfigurationCache(const InternalSettings &decoration)
{
    adwaitaCompactModeCache() = StyleConfigData::adwaitaCompactMode();
    depthCache() = StyleConfigData::depthMode() != 0;
    tonalButtonsCache() = StyleConfigData::buttonTonal() && StyleConfigData::depthMode() == 0;
    depthRecipeCache() = {
        .edgeLit = StyleConfigData::depthEdgeLit(),
        .edgeAlpha = StyleConfigData::depthEdgeAlpha() / 100.0,
        .ringAlpha = StyleConfigData::depthRingAlpha() / 100.0,
        .highlightAlpha = StyleConfigData::depthHighlightAlpha() / 100.0,
        .shadeAlpha = StyleConfigData::depthShadeAlpha() / 100.0,
        .castAlpha = StyleConfigData::depthCastAlpha() / 100.0,
        .castOffset = StyleConfigData::depthCastOffset(),
        .castBlur = StyleConfigData::depthCastBlur(),
        .castTone = StyleConfigData::depthCastTone(),
        .moulded = StyleConfigData::depthMoulded(),
        .mouldLitAlpha = StyleConfigData::depthMouldLitAlpha() / 100.0,
        .wellTone = StyleConfigData::depthWellTone(),
        .faceLit = StyleConfigData::depthFaceLit() / 100.0,
        .faceShade = StyleConfigData::depthFaceShade() / 100.0,
        .glossStop = StyleConfigData::depthGlossStop() / 100.0,
        .insetHighlightAlpha = StyleConfigData::depthInsetHighlightAlpha() / 100.0,
        .insetShadeAlpha = StyleConfigData::depthInsetShadeAlpha() / 100.0,
        .sweepLit = StyleConfigData::depthSweepLit() / 100.0,
        .sweepShade = StyleConfigData::depthSweepShade() / 100.0,
        .foldAlpha = StyleConfigData::depthFoldAlpha() / 100.0,
    };
    layoutRecipeCache() = {
        .cards = StyleConfigData::layout() != StyleConfigData::LayoutIntegrated,
        .layers = StyleConfigData::layout() == StyleConfigData::LayoutLayers,
        .plane = StyleConfigData::layoutPlane(),
        .view = StyleConfigData::layoutView(),
        .gap = StyleConfigData::layoutGap(),
        .radius = qreal(StyleConfigData::layoutRadius()),
        .innerRadius = qreal(StyleConfigData::layoutInnerRadius()),
        .cast = StyleConfigData::layoutCast() / 100.0,
    };
    // libadwaita pairs 9 px controls with 15 px windows.
    frameRadiusCache() = StyleConfigData::frameCornerRadius() ? StyleConfigData::frameCustomCornerRadius() : decoration.windowCornerRadius() * 9.0 / 15.0;
    windowOpacityCache() = decoration.windowOpacity() / 100.0;
    menuOpacityCache() = StyleConfigData::menuOpacity() / 100.0;
    refreshBlurAvailability();
    highContrastEdgeCache() = StyleConfigData::highContrastEdgeAlpha() / 100.0;
    entryEdgeCache() = StyleConfigData::entryEdgeAlpha() / 100.0;
    destructiveTintCache() = {StyleConfigData::destructiveTint(), StyleConfigData::destructiveTintText()};
    scrollBarSizesCache() = {
        // LibreOffice's Qt renders scroll bars badly with margins at their ends.
        .endMargin = qAppName() == QLatin1String("soffice.bin") ? 0 : StyleConfigData::scrollBarTopBottomMargins(),
        .extent = StyleConfigData::scrollBarSliderThicknessMouseOver() + 2 * StyleConfigData::scrollBarSliderPadding() + 1,
        .minSliderLength = StyleConfigData::scrollBarMinSliderHeight(),
        .handleWidth = StyleConfigData::scrollBarSliderThicknessMouseOver(),
        .restingHandleWidth =
            qMax(1, qRound(StyleConfigData::scrollBarSliderThicknessMouseOver() * StyleConfigData::scrollBarSliderThicknessMouseNotOverPercent() / 100.0)),
    };
}

inline bool isAdwaitaCompactMode()
{
    return adwaitaCompactModeCache();
}

inline bool functionalDepthEnabled()
{
    return depthCache();
}

inline const DepthRecipe &depthRecipe()
{
    return depthRecipeCache();
}

inline bool tonalButtons()
{
    return tonalButtonsCache();
}

//* Every finish but flat gives a control the room a raised one takes: its
//* height, and the margins its face keeps inside it.
inline bool raisedRoom()
{
    return depthCache() || tonalButtonsCache();
}

inline bool mouldedDepth()
{
    return depthCache() && depthRecipeCache().moulded;
}

inline bool highContrast()
{
    return highContrastCache();
}

//* The weight of the text colour BigStyle finds clears 3:1 on every plane.
inline qreal highContrastEdge()
{
    return highContrastEdgeCache();
}

//* The weight of the text colour in an entry's edge, which BigStyle sets
//* where a flat look leaves the fill alone under 3:1.
inline qreal entryEdge()
{
    return entryEdgeCache();
}

//* The hue a destructive answer is tinted with and its label, or invalid
//* colours for libadwaita's opaque fill: BigStyle sets none, or high
//* contrast keeps the fill.
inline std::pair<QColor, QColor> destructiveTint()
{
    const auto &[tint, text] = destructiveTintCache();
    if (highContrastCache() || tint.alpha() == 0 || text.alpha() == 0) {
        return {};
    }
    return {tint, text};
}

//* The weight of an identifying edge, raised to that under high contrast.
inline qreal edgeAlpha(qreal stock)
{
    return highContrastCache() ? std::max(stock, highContrastEdgeCache()) : stock;
}

//* A moulded control's casts: how far each falls from the face and how soft it is.
struct Mould {
    int offset;
    int blur;
};

inline Mould mould(bool toolBar)
{
    const auto &recipe = depthRecipeCache();
    if (toolBar) {
        return {qMin(recipe.castOffset, ToolBarMouldOffset), qMin(recipe.castBlur, ToolBarMouldBlur)};
    }
    return {recipe.castOffset, recipe.castBlur};
}

//* The room a face under depth leaves inside its widget. A raised moulded
//* face is shaded on every side, as far as its cast reaches.
inline QMarginsF depthRoom(bool raised, bool toolBar = false)
{
    if (raised && mouldedDepth()) {
        const Mould cast = mould(toolBar);
        const qreal reach = cast.offset + cast.blur / 2;
        return QMarginsF(reach, reach, reach, reach);
    }
    return QMarginsF(DepthShadowHorizontalInset, DepthShadowTopInset, DepthShadowHorizontalInset, DepthShadowBottomInset);
}

//* How much a control grows past its plain depth size to keep its face's.
inline QSize depthRoomGrowth(bool raised)
{
    const QMarginsF growth = depthRoom(raised) - depthRoom(false);
    return QSize(qRound(growth.left() + growth.right()), qRound(growth.top() + growth.bottom()));
}

//* A label is centred on the face, not on the widget: the face leaves more
//* room below it than above.
inline QRect depthContentRect(const QRect &rect, bool raised)
{
    const QMarginsF room = depthRoom(raised);
    return rect.adjusted(0, 0, 0, qRound(room.top() - room.bottom()));
}

inline const LayoutRecipe &layoutRecipe()
{
    return layoutRecipeCache();
}

inline qreal frameRadius()
{
    return frameRadiusCache();
}

inline const ScrollBarSizes &scrollBarSizes()
{
    return scrollBarSizesCache();
}

//* Windows, menus and bars are opaque under high contrast, and where nothing
//* blurs the desktop behind them, whatever their opacity says.
inline bool opaqueSurfaces()
{
    return highContrastCache() || !blurAvailableCache();
}

inline qreal windowOpacity()
{
    return opaqueSurfaces() ? 1.0 : windowOpacityCache();
}

//* A window takes its alpha channel at creation, which can come before the
//* compositor tells whether it blurs; it is painted opaque if it does not.
inline bool windowsTakeAlphaChannel()
{
    return !highContrastCache() && windowOpacityCache() < 1.0;
}

inline qreal menuOpacity()
{
    return opaqueSurfaces() ? 1.0 : menuOpacityCache();
}

inline qreal checkBoxRadius()
{
    return qMin(6.0, frameRadius());
}

inline qreal cardRadius()
{
    return frameRadius() > 0 ? frameRadius() + 3.0 : 0;
}

inline qreal dialogRadius()
{
    return frameRadius() > 0 ? frameRadius() + 6.0 : 0;
}

inline qreal popoverRadius()
{
    return dialogRadius();
}

inline qreal selectionRadius()
{
    return frameRadius();
}

inline qreal tabRadius()
{
    return frameRadius();
}
}

//* metrics
namespace Metrics
{

// frames
static constexpr int Frame_FrameWidth = 2;

// layout
static constexpr int Layout_TopLevelMarginWidth = 4;
static constexpr int Layout_ChildMarginWidth = 4;
static constexpr int Layout_DefaultSpacing = 4;

// line editors
static constexpr int LineEdit_FrameWidth = 6;

// menu items
static constexpr int Menu_FrameWidth = 0;
static constexpr int MenuItem_MarginWidth = 4;
static constexpr int MenuItem_MarginHeight = 4;
static constexpr int MenuItem_ItemSpacing = 2;

// combobox
static constexpr int ComboBox_FrameWidth = 6;
static constexpr int ComboBox_ItemMarginWidth = 3;

// spinbox
static constexpr int SpinBox_FrameWidth = LineEdit_FrameWidth;
static constexpr int SpinBox_ArrowButtonWidth = 20;

// groupbox title margin
static constexpr int GroupBox_TitleMarginWidth = 4;

// buttons
static constexpr int Button_MinWidth = 80;
static constexpr int Button_MarginWidth = 6;
static constexpr int Button_ItemSpacing = 4;

// tool buttons
static constexpr int ToolButton_MarginWidth = 6;
static constexpr int ToolButton_ItemSpacing = 4;
static constexpr int ToolButton_InlineIndicatorWidth = 12;

// menu button indicator
static constexpr int MenuButton_IndicatorWidth = 20;

// checkboxes and radio buttons
static constexpr int CheckBox_Size = 20;
static constexpr int CheckBox_FocusMarginWidth = 4;
static constexpr int CheckBox_ItemSpacing = 4;

// menubar items
static constexpr int MenuBarItem_MarginWidth = 10;
static constexpr int MenuBarItem_MarginHeight = 6;

// toolbars
static constexpr int ToolBar_FrameWidth = 0;
static constexpr int ToolBar_HandleExtent = 10;
static constexpr int ToolBar_HandleWidth = 6;
static constexpr int ToolBar_SeparatorWidth = 8;
static constexpr int ToolBar_ItemMargin = 1;

// progressbars
static constexpr int ProgressBar_BusyIndicatorSize = 14;
static constexpr int ProgressBar_Thickness = 8;
static constexpr int ProgressBar_ItemSpacing = 4;

// sliders
static constexpr int Slider_TickLength = 8;
static constexpr int Slider_TickMarginWidth = 2;
static constexpr int Slider_ControlThickness = 20;

// tabbar
static constexpr int TabBar_TabMarginHeight = 4;
static constexpr int TabBar_TabMinWidth = 80;
static constexpr int TabBar_TabMinHeight = 30;
static constexpr int TabBar_TabOverlap = 1;
static constexpr int TabBar_BaseOverlap = 2;

// tab widget
static constexpr int TabWidget_MarginWidth = 3;
// Inside the edged card a framed tab widget draws: its edge keeps clear of a
// page's own frames.
static constexpr int TabWidget_FramedMarginWidth = 6;

// toolbox
static constexpr int ToolBox_TabItemSpacing = 4;
static constexpr int ToolBox_TabMarginWidth = 8;

// list headers
static constexpr int Header_MarginWidth = 4;
static constexpr int Header_ItemSpacing = 4;
static constexpr int Header_ArrowSize = 10;

// tree view
static constexpr int ItemView_ItemMarginLeft = 2;
static constexpr int ItemView_ItemMarginRight = 2;
// Normal margin height is 2 to have rows spaced 4
// First and last items will have a bigger top/bottom margin for consistent borders with the outside frame
static constexpr int ItemView_FirstItemTopMarginHeight = 2;
static constexpr int ItemView_ItemMarginTop = 1;
static constexpr int ItemView_ItemMarginBottom = 1;
static constexpr int ItemView_ItemPaddingWidth = 2;

// splitter
static constexpr int Splitter_SplitterWidth = 1;

// shadow dimensions
static constexpr int Shadow_Overlap = 2;

// The share of foreground blended into background for hover effects and the like.
static constexpr qreal Blend_Value = 0.3;

static constexpr qreal Focus_LightenColorValue = 110;
}

}
