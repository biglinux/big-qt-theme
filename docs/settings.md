# Settings reference

Every key the style and the window decoration read from `~/.config/big-qt-themerc`.
BigStyle writes this file; neither part has a settings page of its own.

## Values and when they apply

- Booleans are `true` or `false`. Colours are `r,g,b` or `r,g,b,a`, each 0 to 255.
  Lists are comma separated. A number outside its range is clamped to it.
- An enumeration is stored by the value in the tables below.
- The style rereads the file when it receives the D-Bus signal
  `org.biglinux.BigQtTheme.Style.reparseConfiguration` on `/BigQtThemeStyle`, or
  KDE's `org.kde.KGlobalSettings.notifyChange`. `WindowOpacity` applies to windows
  opened afterwards.
- The decoration rereads it when KWin reconfigures
  (`qdbus6 org.kde.KWin /KWin reconfigure`), and follows `AnimationDurationFactor`
  as soon as `kdeglobals` changes.

Both parts read `AnimationDurationFactor` from `[KDE]` in `kdeglobals`, which
scales their animations (the style's `AnimationsDuration`); at 0 nothing animates,
the busy indicator included.
Both take high contrast from the settings portal's `org.freedesktop.appearance
contrast`; under it `WindowOpacity`, `MenuOpacity` and the `[TitleBarOpacity]`
keys count as 100. The style paints windows, menus and the program's bars
translucent only where the compositor offers blur behind windows, and asks again
each time a window is shown. The style also follows reduced motion: the portal's
`org.freedesktop.appearance reduced-motion`, or on Qt 6.12 and later Qt's own
motion preference, stops every animation.

## `[Style]`: look of Qt programs

Defined in [kstyle/breeze.kcfg](../kstyle/breeze.kcfg).

| Key | Type, range | Default | Effect |
|---|---|---|---|
| `AdwaitaCompactMode` | bool | `false` | Smaller controls and menus, as libadwaita's compact mode |
| `AdwaitaShowIconsOnPushButtons` | bool | `false` | Icons beside push button text, which libadwaita leaves out |
| `DepthMode` | 0 flat, 1 elevated | `0` | Raised controls with relief and a cast shadow |
| `ButtonTonal` | bool | `false` | Without relief, buttons take the opaque button colour, checked ones the selection colour |
| `DepthEdgeLit` | bool | `false` | The edge that identifies a control is light instead of dark |
| `DepthEdgeAlpha` | 0-100 % | `42` | Opacity of that edge |
| `DepthRingAlpha` | 0-100 % | `42` | Opacity of the ring around a raised control |
| `DepthHighlightAlpha` | 0-100 % | `70` | Light band along a raised control's top |
| `DepthShadeAlpha` | 0-100 % | `10` | Shade band along a raised control's foot |
| `DepthCastAlpha` | 0-100 % | `14` | Opacity of the shadow a raised control casts |
| `DepthCastOffset` | 0-8 px | `1` | Distance of that shadow below the control |
| `DepthCastBlur` | 0-16 px | `2` | Softness of that shadow |
| `DepthCastTone` | colour | `0,0,0` | Colour of that shadow |
| `DepthMoulded` | bool | `false` | A raised control is moulded from its plane, lit above left |
| `DepthMouldLitAlpha` | 0-100 % | `0` | Light a moulded control throws up and to the left |
| `DepthWellTone` | colour | `0,0,0,0` | Fill of a text field under depth |
| `DepthFaceLit` | 0-100 % | `12` | Light at the top of a raised face |
| `DepthFaceShade` | 0-100 % | `19` | Shade at the foot of a raised face |
| `DepthGlossStop` | 0-100 % | `0` | Where a glazed face's light ends; 0 is a smooth face |
| `DepthInsetHighlightAlpha` | 0-100 % | `55` | Lit lip of a text field |
| `DepthInsetShadeAlpha` | 0-100 % | `10` | Shaded wall of a text field |
| `DepthSweepLit` | 0-100 % | `21` | Light at the top of a tool bar |
| `DepthSweepShade` | 0-100 % | `3` | Shade where a tool bar's light ends |
| `DepthFoldAlpha` | 0-100 % | `29` | Edge between a tool bar and the content |
| `SidebarBackground` | colour | `0,0,0,0` | Fill of a navigation sidebar; its alpha is the sidebar's opacity, transparent takes the tools area's, so sidebar and toolbars frame the view in one tone |
| `SidebarCurrentTint` | 0-100 % | `0` | Accent tint of the sidebar's current row, which then gets an accent bar and bold text |
| `Layout` | `integrated`, `floating`, `layers` | `integrated` | Content as part of the window, as floating cards, or as stacked layers |
| `LayoutPlane` | colour | `207,211,218` | What lies around the cards: the window, its bars and the gaps |
| `LayoutView` | colour | `252,253,255` | Fill of the floating content card |
| `LayoutGap` | 0-24 px | `6` | Space between the window's edge and a card, and between cards |
| `LayoutRadius` | 0-24 px | `9` | Corner radius of a card toward the window's edge |
| `LayoutInnerRadius` | 0-24 px | `4` | Corner radius where two cards face each other |
| `LayoutCast` | 0-100 % | `0` | Shadow a layered sidebar casts |
| `HighContrastColorScheme` | file name | empty | Colour scheme from `color-schemes/` used under high contrast; a path is refused, empty keeps the desktop's |
| `HighContrastEdgeAlpha` | 0-100 % | `50` | Weight of the text colour in control edges under high contrast |
| `DestructiveTint` | colour | transparent | Hue a dialog's destructive answer is tinted with over its plane, 15 % at rest, 22 % hovered, 30 % pressed; transparent keeps libadwaita's opaque fill |
| `DestructiveTintText` | colour | transparent | Label of a tinted destructive answer |
| `EntryEdgeAlpha` | 0-100 % | `0` | Weight of the text colour in an entry's edge; `0` draws the fill alone, as libadwaita does |
| `DimOpacity` | 0-100 % | `55` | Weight of secondary text over its plane |
| `WindowOpacity` | 0-100 % | `100` | Opacity of main windows and dialogs; declared in the decoration's file, which reads it too |
| `MenuOpacity` | 0-100 % | `100` | Opacity of menus |
| `FrameCornerRadius` | `FCR_DerivedFromWindow`, `FCR_Custom` | `FCR_DerivedFromWindow` | Frame corners at three fifths of `WindowCornerRadius` (libadwaita's 9 px at its 15 px windows), or at `FrameCustomCornerRadius` |
| `FrameCustomCornerRadius` | 0-24 px | `3.0` | Frame corner radius when custom |
| `AnimationsEnabled` | bool | `true` | Hover, focus and press animations |
| `AnimationSteps` | 1-100 | `10` | Steps of an animation |
| `AnimationsDuration` | 0-5000 ms | `200` | Length of an animation, before `AnimationDurationFactor` |
| `StackedWidgetTransitionsEnabled` | bool | `false` | Fade between the pages of a stacked widget |
| `ProgressBarAnimated` | bool | `true` | Moving busy indicator in a progress bar of unknown length |
| `ProgressBarBusyStepDuration` | 16-5000 ms | `800` | Speed of that indicator |
| `ScrollBarSeparator` | bool | `false` | Line between a scroll bar and the content |
| `ScrollBarTopBottomMargins` | 0-20 px | `4` | Space at both ends of the groove |
| `ScrollBarSliderThicknessMouseOver` | 1-50 px | `8` | Handle width under the pointer |
| `ScrollBarSliderThicknessMouseNotOverPercent` | 1-100 % | `38` | Handle width at rest, as a share of the width above |
| `ScrollBarSliderPadding` | 0-20 px | `3` | Space beside the handle |
| `ScrollBarMinSliderHeight` | 5-80 px | `36` | Shortest handle |
| `MnemonicsMode` | `MN_NEVER`, `MN_AUTO`, `MN_ALWAYS` | `MN_AUTO` | Underlined accelerator letters: never, while Alt is held, always |
| `ToolBarDrawItemSeparator` | bool | `true` | Separators between tool bar items |
| `ViewDrawFocusIndicator` | bool | `true` | Ring around the current row of a list or table |
| `SliderDrawTickMarks` | bool | `true` | Tick marks on sliders that ask for them |
| `ViewInvertSortIndicator` | bool | `true` | The sort arrow points down when the largest value is on top |
| `TabBarDrawCenteredTabs` | bool | `false` | Document mode tabs centred too; tabs over a framed page are always centred |
| `DockWidgetDrawFrame` | bool | `false` | Frame around dock widgets |
| `SidePanelDrawFrame` | bool | `false` | Frame around side panels |
| `WindowDragMode` | `WD_NONE`, `WD_MINIMAL`, `WD_FULL` | `WD_MINIMAL` | Drag the window from no empty area, from bars only, or from any empty area |
| `WindowDragWhiteList` | class names | empty | Widgets that also drag the window |
| `WindowDragBlackList` | class names | empty | Widgets that never drag the window |
| `SplitterProxyEnabled` | bool | `false` | Wider grab area on splitter handles |
| `SplitterProxyWidth` | 1-64 px | `12` | Width of that grab area |

## `[Windeco]`: window frame

Defined in [libbreezecommon/breezesettingsdata.kcfg](../libbreezecommon/breezesettingsdata.kcfg),
read by the decoration and, where the style draws next to the bar, by the style.

| Key | Type, range | Default | Effect |
|---|---|---|---|
| `BoldTitle` | bool | `true` | Bold window title |
| `WindowCornerRadius` | 0-24 px | `15` | Corner radius of the window, libadwaita's by default |
| `ButtonShape` | `circle`, `square`, `icon`, `integrated` | `circle` | Minimise, maximise and close as a circle, a rounded square, the glyph alone with its shape under the pointer, or slots laid into the bar |
| `ButtonSize` | 16-32 px | `24` | Side of a window button |

## `[TitleBarOpacity]`: translucent bars

| Key | Type, range | Default | Effect |
|---|---|---|---|
| `TitleBarOpacityActive` | 0-100 % | `100` | Title bar opacity of the active window |
| `TitleBarOpacityInactive` | 0-100 % | `100` | Title bar opacity of other windows |
| `OpaqueMaximizedTitleBars` | bool | `true` | A maximised window's bar is opaque while the window is opaque |
| `BlurTransparentTitleBars` | bool | `true` | Blur behind a translucent bar |
| `ApplyOpacityToHeader` | bool | `true` | The bar's opacity also applies to the program's menu and tool bars |

## `[ShadowStyle]`: window and menu shadows

The frame shadow takes the `Active` keys for the active window and the `Inactive`
keys for the others. Menus and popups take the `Active` keys.

| Key | Type, range | Default | Effect |
|---|---|---|---|
| `ShadowSizeActive`, `ShadowSizeInactive` | `ShadowNone`, `ShadowSmall`, `ShadowMedium`, `ShadowLarge`, `ShadowVeryLarge` | `ShadowLarge` | Size of the shadow; `ShadowLarge` is libadwaita's, the window's lighter out of focus; `ShadowNone` removes it |
| `ShadowStrengthActive`, `ShadowStrengthInactive` | 25-255 | `255` | Opacity of the shadow, as a share of libadwaita's |
| `ShadowColorActive`, `ShadowColorInactive` | colour | `0,0,0` | Colour of the shadow |
