/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2020 Noah Davis <noahadvs@gmail.com>
 * SPDX-FileCopyrightText: 2021-2025 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "breezestyleconfigdata.h"

#include <QColor>
#include <QCoreApplication>
#include <QtGlobal>

namespace Klassy
{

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
static constexpr qreal DimmedOpacity = 0.55;
static constexpr qreal DimmerOpacity = 0.30;
static constexpr qreal SubtitleFontScale = 5.0 / 6.0;
static constexpr int AnimationDuration = 200;
static constexpr int ToolButtonPopupDelay = 250;
static constexpr int ToolTipWakeUpDelay = 350;
static constexpr int ToolTipFallAsleepDelay = 0;
static constexpr qreal DocumentTabAnimationDurationRatio = 0.75;
static constexpr qreal TroughOverlayAlpha = 0.15;
static constexpr qreal TroughHoverOverlayAlpha = 0.20;
static constexpr qreal TroughPressedOverlayAlpha = 0.25;
static constexpr qreal SliderSurfaceMix = 0.80;
static constexpr qreal SliderOutlineAlpha = 0.10;
static constexpr qreal SliderShadowAlpha = 0.20;
static constexpr qreal FocusOutlineAlpha = 0.50;
static constexpr qreal DisabledOpacity = 0.50;
static constexpr qreal StrongDisabledOpacity = 0.30;
static constexpr qreal ToolTipBackgroundAlpha = 0.80;
static constexpr qreal ToolTipBorderAlpha = 0.10;
static constexpr qreal PopoverBorderAlpha = 0.14;
static constexpr qreal BorderAlpha = 0.15;
static constexpr qreal SplitterSeparatorAlpha = 0.06;
static constexpr qreal HeaderTextAlpha = 0.40;
static constexpr qreal HeaderTextHoverAlpha = 0.70;
static constexpr qreal TreeExpanderOpacity = 0.70;
static constexpr qreal TextSelectionAlpha = 0.30;
static constexpr qreal TextSelectionInactiveAlpha = 0.10;
static constexpr qreal CalendarOtherMonthTextAlpha = 0.30;
static constexpr qreal EntryIconOpacity = 0.70;
static constexpr qreal EntryIconPressedOpacity = 0.80;
static constexpr qreal EntryFillMix = 0.10;
static constexpr qreal SpinButtonSeparatorAlpha = 0.10;
static constexpr int FocusOutlineWidth = 2;
static constexpr qreal ButtonFillMix = 0.10;
static constexpr qreal ButtonBorderAlpha = 0.08;
static constexpr qreal CardBorderAlpha = 0.08;
static constexpr qreal ButtonHoverMix = 0.15;
static constexpr qreal ButtonPressedMix = 0.30;
static constexpr qreal ButtonCheckedMix = 0.30;
static constexpr qreal ButtonCheckedHoverMix = 0.35;
static constexpr qreal ButtonCheckedPressedMix = 0.40;
static constexpr qreal TabSelectedMix = ButtonFillMix;
// A QStyle cannot paint outside the rectangle it is given, so a raised face
// shrinks inside its widget to leave room for the cast below it.
static constexpr qreal DepthShadowHorizontalInset = 2.0;
static constexpr qreal DepthShadowTopInset = 2.0;
static constexpr qreal DepthShadowBottomInset = 5.0;
// How far a toolbar's light falls before it is just its plane.
static constexpr int DepthSweepReach = 44;
static constexpr int DepthContentVerticalOffset = -1;
static constexpr int DepthButtonHeight = 38;
static constexpr qreal DocumentTabSelectedMix = SelectedOverlayAlpha;
static constexpr qreal ScrollBarGrooveAlpha = 0.10;
static constexpr qreal ScrollBarHandleAlpha = 0.12;
static constexpr qreal ScrollBarHandleHoverAlpha = 0.40;
static constexpr qreal ScrollBarHandlePressedAlpha = 0.60;
static constexpr int ScrollBarHandleWidth = 8;
static constexpr int ScrollBarHandleNarrowWidth = 3;
static constexpr int ControlHeight = 34;
static constexpr int SpinButtonExtent = 34;
static constexpr int SpinButtonDiameter = 30;
static constexpr int ToolButtonExtent = 34;
static constexpr int CompactToolButtonExtent = 36;
static constexpr qreal CompactToolButtonRadius = 6;
static constexpr int ToolButtonInlineArrowSize = 4;
static constexpr int CompactToolButtonInlineArrowEndPadding = 6;
static constexpr qreal ToolButtonInlineArrowOpacity = 0.55;
static constexpr int UrlNavigatorToggleArrowSize = 6;
static constexpr int DockTitleButtonMargin = 14;
static constexpr int MenuItemHeight = 32;
static constexpr int CompactMenuItemHeight = 28;
static constexpr int MenuMargin = 6;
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
static constexpr int ItemViewHeight = 34;
static constexpr int NavigationSidebarItemHeight = 38;
static constexpr int CompactNavigationSidebarItemHeight = 30;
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
// Room for the cast beside each toolbar control.
static constexpr int ToolBarSpacing = 12;
static constexpr int CompactToolBarMargin = 0;
static constexpr int CompactToolBarSpacing = 0;
static constexpr int CompactMenuBarItemVerticalPadding = 1;
static constexpr int ActionRowHorizontalPadding = 12;
static constexpr int ActionRowItemSpacing = 6;

//* Copies of the configuration this header exposes, refreshed whenever the
//* style loads its configuration. Plain values stay readable during static
//* destruction, when Qt still delivers events and StyleConfigData may be gone.
inline bool &adwaitaModeCache()
{
    static bool value = false;
    return value;
}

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
    QColor wellTone = Qt::transparent;
    qreal faceLit = 0.12;
    qreal faceShade = 0.19;
    qreal glossStop = 0;
    int rim = 0;
    bool recessed = false;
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

inline void refreshConfigurationCache()
{
    adwaitaModeCache() = StyleConfigData::adwaitaMode();
    adwaitaCompactModeCache() = StyleConfigData::adwaitaCompactMode();
    depthCache() = StyleConfigData::depthMode() != 0;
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
        .wellTone = StyleConfigData::depthWellTone(),
        .faceLit = StyleConfigData::depthFaceLit() / 100.0,
        .faceShade = StyleConfigData::depthFaceShade() / 100.0,
        .glossStop = StyleConfigData::depthGlossStop() / 100.0,
        .rim = StyleConfigData::depthRim(),
        .recessed = StyleConfigData::depthRecessed(),
        .insetHighlightAlpha = StyleConfigData::depthInsetHighlightAlpha() / 100.0,
        .insetShadeAlpha = StyleConfigData::depthInsetShadeAlpha() / 100.0,
        .sweepLit = StyleConfigData::depthSweepLit() / 100.0,
        .sweepShade = StyleConfigData::depthSweepShade() / 100.0,
        .foldAlpha = StyleConfigData::depthFoldAlpha() / 100.0,
    };
    frameRadiusCache() = StyleConfigData::frameCornerRadius() ? StyleConfigData::frameCustomCornerRadius() : 9.0;
    windowOpacityCache() = StyleConfigData::windowOpacity() / 100.0;
}

inline bool isAdwaitaMode()
{
    return adwaitaModeCache();
}

inline bool isAdwaitaCompactMode()
{
    return isAdwaitaMode() && adwaitaCompactModeCache();
}

inline bool functionalDepthEnabled()
{
    return isAdwaitaMode() && depthCache();
}

inline const DepthRecipe &depthRecipe()
{
    return depthRecipeCache();
}

inline qreal frameRadius()
{
    return frameRadiusCache();
}

inline qreal windowOpacity()
{
    return windowOpacityCache();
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
// general
static constexpr int ArrowSize = 10;
static constexpr int SmallArrowSize = 5;

// frames
static constexpr int Frame_FrameWidth = 2;
extern qreal Frame_FrameRadius; // set in Helper::loadConfig

// layout
static constexpr int Layout_TopLevelMarginWidth = 10;
static constexpr int Layout_ChildMarginWidth = 6;
static constexpr int Layout_DefaultSpacing = 6;

// line editors
static constexpr int LineEdit_FrameWidth = 6;

// menu items
static constexpr int Menu_FrameWidth = 0;
static constexpr int MenuItem_MarginWidth = 4;
static constexpr int MenuItem_HighlightGap = 4;
static constexpr int MenuItem_ExtraLeftMargin = 4;
static constexpr int MenuItem_MarginHeight = 4;
static constexpr int MenuItem_ItemSpacing = 2;
static constexpr int MenuItem_AcceleratorSpace = 16;
static constexpr int MenuItem_TextLeftMargin = 8;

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
static constexpr int CheckBox_FocusMarginWidth = 2;
static constexpr int CheckBox_ItemSpacing = 4;
extern qreal CheckBox_Radius; // set in Helper::loadConfig

// menubar items
static constexpr int MenuBarItem_MarginWidth = 10;
static constexpr int MenuBarItem_MarginHeight = 6;

// scrollbars
static bool const LibreOfficeScrollBarException =
    (qAppName() == QStringLiteral("soffice.bin")); // LibreOffice Qt renders scrollbars very badly if they are not limited to certain dimensions
static int const &ScrollBar_TopBottomMargins = LibreOfficeScrollBarException ? 0 : StyleConfigData::scrollBarTopBottomMargins();
static int const &ScrollBar_SliderWidthMouseOver = StyleConfigData::scrollBarSliderThicknessMouseOver();
static int const &ScrollBar_SliderWidthMouseNotOver =
    int(std::max(1.0,
                 qreal(ScrollBar_SliderWidthMouseOver)
                     * (LibreOfficeScrollBarException ? 1.0 : qreal(StyleConfigData::scrollBarSliderThicknessMouseNotOverPercent()) / 100.0f)));
static int const &ScrollBar_MinSliderHeight = StyleConfigData::scrollBarMinSliderHeight();
static int const &ScrollBarSliderPadding = StyleConfigData::scrollBarSliderPadding();
static int const &ScrollBar_Extent = int(ScrollBar_SliderWidthMouseOver + (ScrollBarSliderPadding * 2) + 1);
static int ScrollBar_NoButtonHeight = (ScrollBar_Extent - ScrollBar_SliderWidthMouseOver) / 2 + ScrollBar_TopBottomMargins;
static int const &ScrollBar_SingleButtonHeight = ScrollBar_Extent + ScrollBar_TopBottomMargins;
static int const &ScrollBar_DoubleButtonHeight = 2 * ScrollBar_Extent + ScrollBar_TopBottomMargins;
static int const &ScrollBarTopOneButtonSpacing = LibreOfficeScrollBarException ? 0 : StyleConfigData::scrollBarTopOneButtonSpacing();
static int const &ScrollBarBottomOneButtonSpacing = LibreOfficeScrollBarException ? 0 : StyleConfigData::scrollBarBottomOneButtonSpacing();
static int const &ScrollBarTopTwoButtonSpacing = StyleConfigData::scrollBarTopTwoButtonSpacing();
static int const &ScrollBarBottomTwoButtonSpacing = StyleConfigData::scrollBarBottomTwoButtonSpacing();

// toolbars
static constexpr int ToolBar_FrameWidth = 0;
static constexpr int ToolBar_HandleExtent = 10;
static constexpr int ToolBar_HandleWidth = 6;
static constexpr int ToolBar_SeparatorWidth = 8;
static constexpr int ToolBar_ExtensionWidth = 20;
static constexpr int ToolBar_ItemMargin = 6;
static constexpr int ToolBar_ItemSpacing = 0;
static constexpr int ToolBar_SeparatorVerticalMargin = 2;

// progressbars
static constexpr int ProgressBar_BusyIndicatorSize = 14;
static constexpr int ProgressBar_Thickness = 6;
static constexpr int ProgressBar_ItemSpacing = 4;

// mdi title bar
static constexpr int TitleBar_MarginWidth = 4;

// sliders
static constexpr int Slider_TickLength = 8;
static constexpr int Slider_TickMarginWidth = 2;
static constexpr int Slider_GrooveThickness = 6;
static constexpr int Slider_ControlThickness = 20;

// tabbar
static constexpr int TabBar_TabMarginHeight = 4;
static constexpr int TabBar_TabMarginWidth = 8;
static constexpr int TabBar_TabMinWidth = 80;
static constexpr int TabBar_TabMinHeight = 30;
static constexpr int TabBar_TabItemSpacing = 8;
static constexpr int TabBar_TabOverlap = 1;
static constexpr int TabBar_BaseOverlap = 2;

// tab widget
static constexpr int TabWidget_MarginWidth = 3;

// toolbox
static constexpr int ToolBox_TabMinWidth = 80;
static constexpr int ToolBox_TabItemSpacing = 4;
static constexpr int ToolBox_TabMarginWidth = 8;

// tooltips
static constexpr int ToolTip_FrameWidth = 3;

// list headers
static constexpr int Header_MarginWidth = 6;
static constexpr int Header_ItemSpacing = 4;
static constexpr int Header_ArrowSize = ArrowSize;

// tree view
static constexpr int ItemView_ArrowSize = ArrowSize;
static constexpr int ItemView_ItemMarginLeft = 2;
static constexpr int ItemView_ItemMarginRight = 2;
// Normal margin height is 2 to have rows spaced 4
// First and last items will have a bigger top/bottom margin for consistent borders with the outside frame
static constexpr int ItemView_FirstItemTopMarginHeight = 2;
static constexpr int ItemView_ItemMarginTop = 1;
static constexpr int ItemView_ItemMarginBottom = 1;
static constexpr int ItemView_ItemPaddingWidth = 2;
static constexpr int ItemView_ItemPaddingHeight = 2;
static constexpr int SidePanel_ItemMarginWidth = 4;

// splitter
static constexpr int Splitter_SplitterWidth = 1;

// shadow dimensions
static constexpr int Shadow_Overlap = 2;

// Value used to blend background and foreground,
// used for hover effects and similar.
static constexpr qreal Blend_Value = 0.3;

static constexpr qreal Focus_LightenColorValue = 110;
}

}
