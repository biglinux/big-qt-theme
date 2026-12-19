/* SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2016 The Qt Company Ltd.
 * SPDX-FileCopyrightText: 2021 Noah Davis <noahadvs@gmail.com>
 * SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>
 * SPDX-FileCopyrightText: 2021-2025 Paul A McAuley <kde@paulmcauley.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezestyle.h"

#include "animationfactor.h"
#include "breezeanimations.h"
#include "breezeblurregions.h"
#include "breezeframeshadow.h"
#include "breezemdiwindowshadow.h"
#include "breezemetrics.h"
#include "breezemnemonics.h"
#include "breezepropertynames.h"
#include "breezesplitterproxy.h"
#include "breezestyleconfigdata.h"
#include "breezetoolsarea.h"
#include "breezetranslucentbackground.h"
#include "breezewindowdrag.h"
#include "breezewindowshadows.h"
#include "fontweight.h"
#include "portalappearance.h"
#include "titlebaropacity.h"
#include "windowbuttonglyph.h"

#include <KColorScheme>
#include <KColorUtils>
#include <KWindowEffects>
#include <kguiaddons_version.h>

#include <QAbstractItemView>
#include <QApplication>
#include <QCalendar>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDial>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGraphicsItem>
#include <QGraphicsOpacityEffect>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHoverEvent>
#include <QIconEngine>
#include <QItemDelegate>
#include <QLineEdit>
#include <QListView>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSplitterHandle>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QStyleHints>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar>
#include <QToolBox>
#include <QToolButton>
#include <QTreeView>
#include <QWindow>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <optional>

#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
#include <QAccessibilityHints>
#endif

#include <QDBusConnection>

#include "breeze_logging.h"

constexpr auto CalendarViewObjectName = "qt_calendar_calendarview";

// Secondary text: BigStyle derives the weight that keeps it at 4.5:1 on every
// plane it is read on; high contrast raises it to libadwaita's.
qreal dimmedOpacity()
{
    const qreal opacity = Big::StyleConfigData::dimOpacity() / 100.0;
    return Big::AdwaitaMetrics::highContrast() ? std::max(opacity, Big::AdwaitaMetrics::HighContrastDimOpacity) : opacity;
}
constexpr auto CalendarNavigationObjectName = "qt_calendar_navigationbar";
constexpr auto CalendarBackgroundRoleProperty = "_bigCalendarNavigationBackgroundRole";
constexpr auto CalendarForegroundRoleProperty = "_bigCalendarNavigationForegroundRole";
constexpr auto CalendarFramePaletteProperty = "_bigAdwaitaCalendarFramePalette";
constexpr auto CalendarFrameBackgroundRoleProperty = "_bigAdwaitaCalendarFrameBackgroundRole";
constexpr auto CalendarFrameAutoFillProperty = "_bigAdwaitaCalendarFrameAutoFill";
constexpr auto StatusBarAutoFillProperty = "_bigAdwaitaStatusBarAutoFill";
// On a view or Dolphin's status bar the style polished: they follow their window's translucency.
constexpr auto TranslucentPlaneProperty = "_bigTranslucentPlane";
// On a viewport the style cleared for a window that shows through: its own fill, given back.
constexpr auto TranslucentViewportFillProperty = "_bigTranslucentViewportFill";
constexpr auto StatusBarBackgroundRoleProperty = "_bigAdwaitaStatusBarBackgroundRole";
constexpr auto CalendarFrameMarginsProperty = "_bigAdwaitaCalendarFrameMargins";
constexpr auto CalendarFrameSpacingProperty = "_bigAdwaitaCalendarFrameSpacing";
constexpr auto ItemViewHoveredIndexProperty = "_bigAdwaitaHoveredIndex";
constexpr auto SidePanelPaletteProperty = "_bigAdwaitaSidePanelPalette";
constexpr auto ItemListPaletteProperty = "_bigItemListPalette";
constexpr auto SidePanelFrameShapeProperty = "_bigAdwaitaSidePanelFrameShape";
constexpr auto SidePanelViewOwnedProperty = "_bigAdwaitaSidePanelViewOwned";
constexpr auto SidePanelViewValueProperty = "_bigAdwaitaSidePanelViewValue";
constexpr auto SidePanelFontProperty = "_bigAdwaitaSidePanelFont";
constexpr auto SidePanelAutoFillProperty = "_bigAdwaitaSidePanelAutoFill";
constexpr auto TextSelectionPaletteProperty = "_bigAdwaitaTextSelectionPalette";
constexpr auto SpinBoxEditorPaletteProperty = "_bigAdwaitaSpinBoxEditorPalette";
// On a window in its title bar's tone: the palette it had before.
constexpr auto TitleBarTonePaletteProperty = "_bigTitleBarTonePalette";
constexpr auto ComboPopupMinimumWidthProperty = "_bigAdwaitaComboPopupMinimumWidth";
constexpr auto PushButtonAutoDefaultProperty = "_bigAdwaitaPushButtonAutoDefault";
constexpr auto BarContentsMarginsProperty = "_bigAdwaitaBarContentsMargins";
constexpr auto EntryActionEffectProperty = "_bigAdwaitaEntryActionEffect";
constexpr auto ButtonVisualFocusProperty = "_bigAdwaitaButtonVisualFocus";
constexpr auto TabVisualFocusProperty = "_bigAdwaitaTabVisualFocus";
constexpr auto SliderVisualFocusProperty = "_bigAdwaitaSliderVisualFocus";
constexpr auto DialVisualFocusProperty = "_bigAdwaitaDialVisualFocus";
constexpr auto GroupBoxVisualFocusProperty = "_bigAdwaitaGroupBoxVisualFocus";
constexpr auto DockMaskProperty = "_bigAdwaitaDockMask";
// Kept on the QWindow the blur was asked for, so a new platform window asks again.
constexpr auto WindowBlurRectProperty = "_bigWindowBlurRect";
constexpr auto WindowBlurRadiusProperty = "_bigWindowBlurRadius";
constexpr auto ToolsAreaBlurRectProperty = "_bigToolsAreaBlurRect";
constexpr auto LayoutCardProperty = "_bigLayoutCard";
constexpr auto LayoutCardViewProperty = "_bigLayoutCardView";

namespace BigPrivate
{

//* Set while the style itself changes a widget's palette, so the event filter
//* can tell those changes from the application's.
int stylePaletteChanges = 0;

//* A palette the style derives from a snapshot of the widget's own.
void setStylePalette(QWidget *widget, const QPalette &palette)
{
    ++stylePaletteChanges;
    widget->setPalette(palette);
    --stylePaletteChanges;
}

//* Dolphin labels a selected item in the selection text colour, white in most
//* schemes, which does not read on the light accent tint the style selects
//* with; its view takes the view's own text there. Dolphin reads the palette
//* from the viewport, a QGraphicsView, once, and from its scene afterwards.
void updateItemListPalette(QWidget *viewport)
{
    QPalette palette = viewport->palette();
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
        palette.setColor(group, QPalette::HighlightedText, palette.color(group, QPalette::Text));
    }
    setStylePalette(viewport, palette);
    if (const auto graphicsView = qobject_cast<QGraphicsView *>(viewport); graphicsView && graphicsView->scene()) {
        QPalette scenePalette = graphicsView->scene()->palette();
        for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
            scenePalette.setColor(group, QPalette::HighlightedText, palette.color(group, QPalette::Text));
        }
        graphicsView->scene()->setPalette(scenePalette);
    }
}

//* Kirigami hands a disabled Qt Quick control a palette whose every group holds
//* the disabled colours, so its active accent is already the dimmed one; a mark
//* dims the application's accent instead, as in Qt Widgets.
QPalette quickMarkPalette(const QPalette &palette)
{
    if (palette.currentColorGroup() != QPalette::Disabled
        || palette.color(QPalette::Active, Big::AccentRole) != palette.color(QPalette::Disabled, Big::AccentRole)) {
        return palette;
    }
    QPalette marked(palette);
    const QPalette &application = QApplication::palette();
    marked.setColor(QPalette::Active, Big::AccentRole, application.color(QPalette::Active, Big::AccentRole));
    marked.setColor(QPalette::Active, QPalette::Highlight, application.color(QPalette::Active, QPalette::Highlight));
    marked.setColor(QPalette::Active, QPalette::HighlightedText, application.color(QPalette::Active, QPalette::HighlightedText));
    return marked;
}

class PainterStateSaver
{
public:
    PainterStateSaver(QPainter *painter)
        : m_painter(painter)
    {
        m_painter->save();
    }

    ~PainterStateSaver()
    {
        m_painter->restore();
    }

private:
    QPainter *const m_painter;
};

// needed to keep track of tabbars when being dragged
class TabBarData : public QObject
{
public:
    //* constructor
    explicit TabBarData()
        : QObject()
    {
    }

    //* assign target tabBar
    void lock(const QWidget *widget)
    {
        _tabBar = widget;
    }

    //* true if tabbar is locked
    bool isLocked(const QWidget *widget) const
    {
        return _tabBar && _tabBar.data() == widget;
    }

    //* release
    void release()
    {
        _tabBar.clear();
    }

private:
    //* pointer to target tabBar
    Big::WeakPointer<const QWidget> _tabBar;
};

//* needed to have spacing added to items in combobox
class ComboBoxItemDelegate : public QItemDelegate
{
public:
    //* constructor
    explicit ComboBoxItemDelegate(QAbstractItemView *parent)
        : QItemDelegate(parent)
        , _proxy(parent->itemDelegate())
        , _itemMargin(Big::Metrics::ComboBox_ItemMarginWidth)
    {
        QObject *owner = parent;
        while (owner && !_comboBox) {
            _comboBox = qobject_cast<QComboBox *>(owner);
            owner = owner->parent();
        }
    }

    //* paint
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        painter->setRenderHints(QPainter::Antialiasing);
        // if the app sets an item delegate that isn't the default, use its drawing...
        if (_proxy && _proxy->metaObject()->className() != QStringLiteral("QComboBoxDelegate")) {
            _proxy.data()->paint(painter, option, index);
            return;
        }

        const bool isCurrentItem = _comboBox && index.row() == _comboBox->currentIndex();

        // otherwise we draw the selected/highlighted background ourselves.
        if (option.showDecorationSelected && ((option.state & QStyle::State_Selected) || (isCurrentItem))) {
            using namespace Big;

            auto color = option.palette.color((option.state & QStyle::State_Enabled) ? QPalette::Normal : QPalette::Disabled, QPalette::WindowText);
            color.setAlphaF(color.alphaF() * AdwaitaMetrics::SelectedOverlayAlpha);
            painter->setPen(Qt::NoPen);
            painter->setBrush(color);
            const qreal radius = AdwaitaMetrics::frameRadius();
            painter->drawRoundedRect(QRectF(option.rect).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
        }

        // and ask the base class to do everything else for us besides the selected/highlighted part which we just did
        auto opt = option;
        opt.showDecorationSelected = false;
        opt.state &= ~QStyle::State_Selected;

        const int horizontalInset = Big::AdwaitaMetrics::MenuMargin + Big::AdwaitaMetrics::MenuPadding;
        opt.rect.adjust(horizontalInset, 0, -horizontalInset, 0);
        QItemDelegate::paint(painter, opt, index);
    }

    //* the delegate this one took the place of
    QAbstractItemDelegate *proxy() const
    {
        return _proxy.data();
    }

    //* size hint for index
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        // get size from either proxy or parent class
        auto size(_proxy ? _proxy.data()->sizeHint(option, index) : QItemDelegate::sizeHint(option, index));

        // adjust and return
        if (size.isValid()) {
            size.rheight() += _itemMargin * 2;
            size.setWidth(
                qMax(size.width() + Big::AdwaitaMetrics::MenuIndicatorSize + Big::Metrics::MenuItem_ItemSpacing, Big::AdwaitaMetrics::PopoverMinimumWidth));
        }
        return size;
    }

private:
    //* proxy
    Big::WeakPointer<QAbstractItemDelegate> _proxy;

    Big::WeakPointer<QComboBox> _comboBox;

    //* margin
    int _itemMargin;
};

//_______________________________________________________________
bool isProgressBarHorizontal(const QStyleOptionProgressBar *option)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return option && (option->state & QStyle::State_Horizontal);
#else
    return option && ((option->state & QStyle::State_Horizontal) || option->orientation == Qt::Horizontal);
#endif
}

bool isCalendarViewWidget(const QWidget *widget)
{
    while (widget && widget->objectName() != QLatin1String(CalendarViewObjectName)) {
        widget = widget->parentWidget();
    }
    return widget != nullptr;
}

const QCalendarWidget *calendarForWidget(const QWidget *widget)
{
    while (widget) {
        if (const auto calendar = qobject_cast<const QCalendarWidget *>(widget)) {
            return calendar;
        }
        widget = widget->parentWidget();
    }
    return nullptr;
}

bool isCalendarNavigationButton(const QWidget *widget)
{
    return qobject_cast<const QToolButton *>(widget) && widget->parentWidget()
        && widget->parentWidget()->objectName() == QLatin1String(CalendarNavigationObjectName);
}

bool isEntryActionButton(const QWidget *widget)
{
    const auto toolButton = qobject_cast<const QToolButton *>(widget);
    return toolButton && qobject_cast<const QLineEdit *>(widget->parentWidget()) && toolButton->defaultAction();
}

bool buttonHasVisualFocus(const QWidget *widget, bool styleOptionFocus)
{
    const auto comboBox = qobject_cast<const QComboBox *>(widget);
    const bool ownsVisualFocus = qobject_cast<const QAbstractButton *>(widget) || (comboBox && !comboBox->isEditable());
    return ownsVisualFocus ? widget->property(ButtonVisualFocusProperty).toBool() : styleOptionFocus;
}

QFont scaledFont(QFont font, qreal factor)
{
    if (font.pointSizeF() > 0) {
        font.setPointSizeF(font.pointSizeF() * factor);
    } else if (font.pixelSize() > 0) {
        font.setPixelSize(qMax(1, qRound(font.pixelSize() * factor)));
    }
    return font;
}

//* A flat group box titles its section larger and bold; layout and painting share this font.
QFont groupBoxTitleFont(const QStyleOptionGroupBox *option, const QWidget *widget)
{
    QFont font = widget ? widget->font() : qApp->font("QGroupBox");
    if (option->features == QStyleOptionFrame::Flat && !(option->subControls & QStyle::SC_GroupBoxCheckBox)) {
        font = Big::withWeight(scaledFont(font, Big::AdwaitaMetrics::GroupBoxTitleFontScale), QFont::Bold);
    }
    return font;
}

int calendarDayColumn(const QCalendarWidget *calendar, const QStyleOptionViewItem *option)
{
    if (!calendar || !option) {
        return -1;
    }

    int dayColumn = option->index.column();
    if (calendar->verticalHeaderFormat() != QCalendarWidget::NoVerticalHeader) {
        --dayColumn;
    }
    return dayColumn >= 0 && dayColumn < 7 ? dayColumn : -1;
}

QDate calendarCellDate(const QCalendarWidget *calendar, const QStyleOptionViewItem *option)
{
    if (!calendar || !option || option->index.row() <= 0) {
        return {};
    }
    const int dayColumn = calendarDayColumn(calendar, option);
    if (dayColumn < 0) {
        return {};
    }

    const auto calendarSystem = calendar->calendar();
    const QDate firstOfMonth(calendar->yearShown(), calendar->monthShown(), 1, calendarSystem);
    const int firstDayOffset = (firstOfMonth.dayOfWeek(calendarSystem) - int(calendar->firstDayOfWeek()) + 7) % 7;
    const int dayOffset = (option->index.row() - 1) * 7 + dayColumn - firstDayOffset;
    return firstOfMonth.addDays(dayOffset);
}

bool isCalendarCurrentDate(const QCalendarWidget *calendar, const QStyleOptionViewItem *option)
{
    return calendarCellDate(calendar, option) == QDate::currentDate();
}

bool hasDefaultCalendarWeekendFormats(const QCalendarWidget *calendar)
{
    if (!calendar) {
        return false;
    }
    const auto saturdayFormat = calendar->weekdayTextFormat(Qt::Saturday);
    const auto sundayFormat = calendar->weekdayTextFormat(Qt::Sunday);
    return saturdayFormat.properties().size() == 1 && sundayFormat.properties().size() == 1 && saturdayFormat.foreground() == sundayFormat.foreground();
}

bool usesDefaultCalendarWeekendForeground(const QCalendarWidget *calendar, const QStyleOptionViewItem *option)
{
    if (!calendar || !option || !hasDefaultCalendarWeekendFormats(calendar)) {
        return false;
    }
    const int dayColumn = calendarDayColumn(calendar, option);
    if (dayColumn < 0) {
        return false;
    }
    const int firstDay = int(calendar->firstDayOfWeek());
    const auto columnDay = Qt::DayOfWeek((firstDay - 1 + dayColumn) % 7 + 1);
    if (columnDay != Qt::Saturday && columnDay != Qt::Sunday) {
        return false;
    }
    const auto foreground = option->index.data(Qt::ForegroundRole);
    return foreground.canConvert<QBrush>() && foreground.value<QBrush>() == calendar->weekdayTextFormat(columnDay).foreground();
}

QColor calendarOtherMonthTextColor(const QCalendarWidget *calendar, const QStyleOptionViewItem *option)
{
    const QDate cellDate = calendarCellDate(calendar, option);
    if (!calendar || !option || !cellDate.isValid() || cellDate.month(calendar->calendar()) == calendar->monthShown()) {
        return {};
    }

    const auto dateForeground = calendar->dateTextFormat(cellDate).foreground();
    if (dateForeground.style() != Qt::NoBrush) {
        return dateForeground.color();
    }

    const auto weekday = Qt::DayOfWeek(cellDate.dayOfWeek(calendar->calendar()));
    const auto weekdayForeground = calendar->weekdayTextFormat(weekday).foreground();
    const bool isDefaultWeekend = hasDefaultCalendarWeekendFormats(calendar) && (weekday == Qt::Saturday || weekday == Qt::Sunday);
    if (weekdayForeground.style() != Qt::NoBrush && !isDefaultWeekend) {
        return weekdayForeground.color();
    }

    return calendar->palette().color(QPalette::Text);
}

const QAbstractItemView *itemViewForWidget(const QWidget *widget)
{
    while (widget) {
        if (const auto itemView = qobject_cast<const QAbstractItemView *>(widget)) {
            return itemView;
        }
        widget = widget->parentWidget();
    }
    return nullptr;
}

//* What an item view is, for painting its cells. Cells are painted far more
//* often than a view changes, so this is found once per view, found again
//* when a property on it changes (eventFilter()) and dropped when it goes.
enum class ItemViewKind {
    Plain,
    SidePanel,
    CompletionBox,
    Calendar,
    //* Its view mode is read at use: setViewMode() sends no event.
    List,
};

QHash<const QAbstractItemView *, std::optional<ItemViewKind>> &itemViewKinds()
{
    static QHash<const QAbstractItemView *, std::optional<ItemViewKind>> kinds;
    return kinds;
}

ItemViewKind itemViewKind(const QAbstractItemView *itemView)
{
    auto &kinds = itemViewKinds();
    const auto found = kinds.constFind(itemView);
    if (found != kinds.cend() && found->has_value()) {
        return **found;
    }
    if (found == kinds.cend()) {
        QObject::connect(itemView, &QObject::destroyed, itemView, [itemView]() {
            itemViewKinds().remove(itemView);
        });
    }
    ItemViewKind kind = ItemViewKind::Plain;
    if (itemView->property(Big::PropertyNames::sidePanelView).toBool() || itemView->inherits("KFilePlacesView")) {
        kind = ItemViewKind::SidePanel;
    } else if (itemView->inherits("KCompletionBox")) {
        kind = ItemViewKind::CompletionBox;
    } else if (isCalendarViewWidget(itemView)) {
        kind = ItemViewKind::Calendar;
    } else if (qobject_cast<const QListView *>(itemView)) {
        kind = ItemViewKind::List;
    }
    kinds.insert(itemView, kind);
    return kind;
}

void forgetItemViewKind(const QObject *object)
{
    auto &kinds = itemViewKinds();
    if (const auto found = kinds.find(qobject_cast<const QAbstractItemView *>(object)); found != kinds.end()) {
        found->reset();
    }
}

//* Whether a cell's widget is QCalendarWidget's day table.
bool isCalendarCell(const QWidget *widget)
{
    if (const auto itemView = qobject_cast<const QAbstractItemView *>(widget)) {
        return itemViewKind(itemView) == ItemViewKind::Calendar;
    }
    return isCalendarViewWidget(widget);
}

bool isCompletionBoxWidget(const QWidget *widget)
{
    const auto itemView = itemViewForWidget(widget);
    return itemView && itemViewKind(itemView) == ItemViewKind::CompletionBox;
}

bool isNavigationSidebarItem(const QWidget *widget, const QStyleOptionViewItem *option = nullptr)
{
    if (!widget && option) {
        widget = qobject_cast<const QWidget *>(option->styleObject);
    }
    const auto itemView = itemViewForWidget(widget);
    if (!itemView) {
        return false;
    }
    switch (itemViewKind(itemView)) {
    case ItemViewKind::SidePanel:
        return true;
    case ItemViewKind::List: {
        // Some applications implement their preferences sidebar with a plain
        // icon-mode QListView instead of KPageView. A full-width, single-column
        // icon item has the same navigation semantics; grid/file views do not.
        const auto listView = static_cast<const QListView *>(itemView);
        return option && listView->viewMode() == QListView::IconMode && listView->model() && listView->model()->columnCount() == 1
            && option->rect.width() >= listView->viewport()->width() - 2 * Big::AdwaitaMetrics::SelectionHorizontalInset;
    }
    default:
        return false;
    }
}

bool isUrlNavigatorWidget(const QWidget *widget)
{
    while (widget) {
        if (widget->inherits("KUrlNavigator")) {
            return true;
        }
        widget = widget->parentWidget();
    }
    return false;
}

//* A flat button of a toolbar or of a location bar: the tonal and moulded
//* looks face it at rest, as GTK faces a header bar's buttons.
bool isToolBarButton(const QStyleOption *option, const QWidget *widget)
{
    if (isUrlNavigatorWidget(widget)) {
        return true;
    }
    if (!(option->state & QStyle::State_AutoRaise)) {
        return false;
    }
    for (const QWidget *parent = widget ? widget->parentWidget() : nullptr; parent; parent = parent->parentWidget()) {
        if (qobject_cast<const QToolBar *>(parent)) {
            return true;
        }
    }
    return false;
}

bool isUrlNavigatorToggleButton(const QWidget *widget)
{
    return widget && QString::fromLatin1(widget->metaObject()->className()).endsWith(QLatin1String("KUrlNavigatorToggleButton"));
}

//* A view of files or items on the Base plane, which the application did not style.
bool isContentView(const QAbstractScrollArea *scrollArea)
{
    const QWidget *viewport = scrollArea->viewport();
    return viewport && viewport->backgroundRole() == QPalette::Base && scrollArea->styleSheet().isEmpty()
        && (scrollArea->inherits("KItemListContainer") || scrollArea->inherits("KItemListContainerViewport")
            || qobject_cast<const QAbstractItemView *>(scrollArea));
}

//* While windows are translucent a content view is painted at their opacity
//* (Style::eventFilterScrollArea), as GTK paints its content plane, rather
//* than filled solid.
bool isTranslucentContentView(const QAbstractScrollArea *scrollArea)
{
    return Big::AdwaitaMetrics::windowOpacity() < 1.0 && !scrollArea->property(Big::PropertyNames::sidePanelView).toBool()
        && !scrollArea->inherits("QComboBoxListView") && isContentView(scrollArea);
}

//* WCAG contrast between two opaque colours.
qreal contrastRatio(const QColor &first, const QColor &second)
{
    const auto luminance = [](const QColor &color) {
        const auto channel = [](qreal value) {
            return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF()) + 0.0722 * channel(color.blueF());
    };
    const qreal a = luminance(first);
    const qreal b = luminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

//* Text dimmed by the dim weight over its background, raised until it reads at
//* 4.5:1 there.
QColor readableDimmedText(const QColor &text, const QColor &background)
{
    for (int percent = qRound(dimmedOpacity() * 100); percent < 100; ++percent) {
        const QColor ink = KColorUtils::mix(background, text, percent / 100.0);
        if (contrastRatio(ink, background) >= 4.5) {
            return ink;
        }
    }
    return text;
}

//* A navigation sidebar's fill: BigStyle's, or without it the tools area's, so
//* the sidebar and the toolbars above it frame the view in one tone, as
//* libadwaita's sidebar and header bar do.
QColor sidebarFill(const QColor &toolsArea)
{
    const QColor configured = Big::StyleConfigData::sidebarBackground();
    if (configured.alpha() > 0) {
        return configured;
    }
    QColor plane = toolsArea;
    plane.setAlphaF(Big::AdwaitaMetrics::windowOpacity());
    return plane;
}

//* KIO draws the Places section titles in 60 % WindowText over 40 % Window
//* (KFilePlacesViewDelegate::drawSectionHeader). This is the Window that turns
//* that mix into secondary text: the dim weight over the sidebar, raised until
//* it reads at 4.5:1 there, on a translucent sidebar both where the desktop
//* behind is white and where it is black.
QColor placesSectionTitleWindow(const QColor &text, const QColor &window, const QColor &toolsArea)
{
    QColor plane = sidebarFill(toolsArea);
    if (Big::AdwaitaMetrics::windowOpacity() >= 1.0) {
        plane = KColorUtils::overlayColors(window, plane);
    }
    const QList<QColor> backgrounds =
        plane.alpha() == 255 ? QList<QColor>{plane} : QList<QColor>{KColorUtils::overlayColors(Qt::white, plane), KColorUtils::overlayColors(Qt::black, plane)};
    plane.setAlpha(255);

    const auto channel = [](int ink, int text) {
        return std::clamp(int(std::lround((ink * 100 - text * 60) / 40.0)), 0, 255);
    };
    for (int percent = qRound(dimmedOpacity() * 100); percent < 100; ++percent) {
        const QColor ink = KColorUtils::mix(plane, text, percent / 100.0);
        const QColor base(channel(ink.red(), text.red()), channel(ink.green(), text.green()), channel(ink.blue(), text.blue()));
        // The pen as KIO computes it, in integers.
        const QColor title((text.red() * 60 + base.red() * 40) / 100,
                           (text.green() * 60 + base.green() * 40) / 100,
                           (text.blue() * 60 + base.blue() * 40) / 100);
        if (std::all_of(backgrounds.cbegin(), backgrounds.cend(), [&title](const QColor &background) {
                return contrastRatio(title, background) >= 4.5;
            })) {
            return base;
        }
    }
    return text;
}

//* A navigation sidebar docked in a main window is a card of the floating and
//* layers layouts.
bool isLayoutSidebar(const QWidget *widget)
{
    if (!Big::AdwaitaMetrics::layoutRecipe().cards || !qobject_cast<const QAbstractScrollArea *>(widget) || !widget->styleSheet().isEmpty()
        || !(widget->property(Big::PropertyNames::sidePanelView).toBool() || widget->inherits("KFilePlacesView"))) {
        return false;
    }
    const auto dock = qobject_cast<const QDockWidget *>(widget->parentWidget());
    return dock && dock->widget() == widget && !dock->isFloating() && qobject_cast<const QMainWindow *>(dock->parentWidget());
}

//* A main window docking a sidebar card lies on the layout's plane.
bool hasLayoutSidebar(const QMainWindow *window)
{
    if (!Big::AdwaitaMetrics::layoutRecipe().cards) {
        return false;
    }
    const auto docks = window->findChildren<QDockWidget *>(QString(), Qt::FindDirectChildrenOnly);
    return std::any_of(docks.cbegin(), docks.cend(), [](const QDockWidget *dock) {
        return dock->widget() && isLayoutSidebar(dock->widget());
    });
}

//* The floating layout's content card: beside a sidebar card, the central
//* frame of a main window or the page stack of its central tab widget. A
//* scroll area is left out, as its viewport would fill the card's corners.
bool isLayoutContent(const QWidget *widget)
{
    const auto &layout = Big::AdwaitaMetrics::layoutRecipe();
    if (!layout.cards || layout.layers || !qobject_cast<const QFrame *>(widget) || qobject_cast<const QAbstractScrollArea *>(widget)) {
        return false;
    }
    const QWidget *central =
        qobject_cast<const QStackedWidget *>(widget) && qobject_cast<const QTabWidget *>(widget->parentWidget()) ? widget->parentWidget() : widget;
    const auto window = qobject_cast<const QMainWindow *>(central->parentWidget());
    return window && window->centralWidget() == central && hasLayoutSidebar(window);
}

//* A tab widget whose pages sit in the edged card: framed, its tab bar shown,
//* and not the floating layout's content card, which draws its own.
bool drawsTabCard(const QStyleOptionTabWidgetFrame *option, const QWidget *widget)
{
    if (!option || option->lineWidth == 0 || option->tabBarSize.isEmpty()) {
        return false;
    }
    return !widget || !isLayoutContent(widget->findChild<QStackedWidget *>(QString(), Qt::FindDirectChildrenOnly));
}

struct LayoutCard {
    QMargins margins;
    //* The corners toward the window's edge, round to the layout's radius.
    Big::Corners outer;
};

//* Where a card lies in its widget, from where the widget lies in its window.
std::optional<LayoutCard> layoutCard(const QWidget *widget)
{
    const bool sidebar = isLayoutSidebar(widget);
    if (!sidebar && !isLayoutContent(widget)) {
        return std::nullopt;
    }
    const auto &layout = Big::AdwaitaMetrics::layoutRecipe();
    const QWidget *window = widget->window();
    const QRect rect(widget->mapTo(window, QPoint()), widget->size());
    // A side at the window's edge keeps the gap from it. Toward the other card
    // the content keeps the gap less the dock separator between them, and a
    // layered sidebar keeps room for its cast.
    const int inward = sidebar ? (layout.layers ? Big::AdwaitaMetrics::LayoutCastReach : 0) : layout.gap - Big::Metrics::Splitter_SplitterWidth;
    const auto side = [&](int distance) {
        return distance < layout.gap ? layout.gap - distance : inward;
    };
    const int left = rect.left();
    const int right = window->width() - 1 - rect.right();
    const int bottom = window->height() - 1 - rect.bottom();
    LayoutCard card{QMargins(side(left), sidebar && layout.layers ? layout.gap : 0, side(right), side(bottom)), Big::Corners()};
    if (left < layout.gap) {
        card.outer |= Big::CornerTopLeft | Big::CornerBottomLeft;
    }
    if (right < layout.gap) {
        card.outer |= Big::CornerTopRight | Big::CornerBottomRight;
    }
    return card;
}

//* A content view on the content card lets the card show through it.
bool isLayoutCardView(const QAbstractScrollArea *scrollArea)
{
    if (!Big::AdwaitaMetrics::layoutRecipe().cards || !isContentView(scrollArea)) {
        return false;
    }
    for (const QWidget *parent = scrollArea->parentWidget(); parent && !parent->isWindow(); parent = parent->parentWidget()) {
        if (isLayoutContent(parent)) {
            return true;
        }
    }
    return false;
}

//* The view keeps its viewport's own fill to give back (restoreLayoutCardView()).
void clearLayoutCardView(QAbstractScrollArea *scrollArea)
{
    if (!scrollArea->property(LayoutCardViewProperty).isValid()) {
        scrollArea->setProperty(LayoutCardViewProperty, scrollArea->viewport()->autoFillBackground());
    }
    scrollArea->viewport()->setAutoFillBackground(false);
}

void restoreLayoutCardView(QAbstractScrollArea *scrollArea)
{
    const QVariant autoFill = scrollArea->property(LayoutCardViewProperty);
    if (autoFill.isValid()) {
        scrollArea->viewport()->setAutoFillBackground(autoFill.toBool());
        scrollArea->setProperty(LayoutCardViewProperty, QVariant());
    }
}

//* A content view on a window that shows through keeps its viewport clear, its
//* surface painted at the window's opacity (Style::eventFilterScrollArea); it
//* takes its own fill back when the window no longer does. A floating layout's
//* card view is left to the card.
bool updateTranslucentViewport(QAbstractScrollArea *scrollArea, bool showsThrough)
{
    QWidget *viewport = scrollArea->viewport();
    if (!viewport || scrollArea->property(LayoutCardViewProperty).isValid()) {
        return false;
    }
    const QVariant ownFill = viewport->property(TranslucentViewportFillProperty);
    if (showsThrough && isTranslucentContentView(scrollArea)) {
        if (!ownFill.isValid()) {
            viewport->setProperty(TranslucentViewportFillProperty, viewport->autoFillBackground());
            viewport->setAutoFillBackground(false);
            return true;
        }
    } else if (ownFill.isValid()) {
        viewport->setAutoFillBackground(ownFill.toBool());
        viewport->setProperty(TranslucentViewportFillProperty, QVariant());
        return true;
    }
    return false;
}

//* The view's surface is the style's to paint: its viewport left clear for it.
bool paintsTranslucentViewport(const QAbstractScrollArea *scrollArea)
{
    return scrollArea->viewport() && scrollArea->viewport()->property(TranslucentViewportFillProperty).isValid();
}

//* Dolphin's status bar continues the file view's opaque fill under it; on a
//* window that shows through, where the view is painted at the window's
//* opacity, an opaque fill would band under it, and the bar keeps its own.
void updateStatusBarPlane(QWidget *statusBar, bool onViewPlane)
{
    const QVariant autoFill = statusBar->property(StatusBarAutoFillProperty);
    if (onViewPlane) {
        if (!autoFill.isValid()) {
            statusBar->setProperty(StatusBarAutoFillProperty, statusBar->autoFillBackground());
            statusBar->setProperty(StatusBarBackgroundRoleProperty, int(statusBar->backgroundRole()));
        }
        statusBar->setAutoFillBackground(true);
        statusBar->setBackgroundRole(QPalette::Base);
    } else if (autoFill.isValid()) {
        statusBar->setAutoFillBackground(autoFill.toBool());
        statusBar->setBackgroundRole(static_cast<QPalette::ColorRole>(statusBar->property(StatusBarBackgroundRoleProperty).toInt()));
        statusBar->setProperty(StatusBarAutoFillProperty, QVariant());
        statusBar->setProperty(StatusBarBackgroundRoleProperty, QVariant());
    }
}

bool usesTextSelectionPalette(const QWidget *widget)
{
    if (qobject_cast<const QTextEdit *>(widget)) {
        return true;
    }
    if (!qobject_cast<const QLineEdit *>(widget)) {
        return false;
    }
    return !qobject_cast<const QAbstractSpinBox *>(widget->parentWidget()) && !qobject_cast<const QComboBox *>(widget->parentWidget());
}

QColor widgetSurfaceColor(const QPalette &fallbackPalette, const QWidget *widget, QPalette::ColorGroup group = QPalette::Active)
{
    const QWidget *surfaceWidget = widget ? widget->parentWidget() : nullptr;
    while (surfaceWidget && surfaceWidget->backgroundRole() == QPalette::NoRole) {
        surfaceWidget = surfaceWidget->parentWidget();
    }

    if (!surfaceWidget) {
        return fallbackPalette.color(group, QPalette::Window);
    }
    // A tool bar keeps Qt's Button role, but paints nothing: it lies on the
    // tools area, in its Window.
    const auto role = qobject_cast<const QToolBar *>(surfaceWidget) ? QPalette::Window : surfaceWidget->backgroundRole();
    return surfaceWidget->palette().color(group, role);
}

//* An entry's fill over its plane: under depth a well, darker than the plane in either scheme.
QColor entryFill(const QColor &surface, const QColor &text)
{
    const QColor wellTone = Big::AdwaitaMetrics::depthRecipe().wellTone;
    if (Big::AdwaitaMetrics::functionalDepthEnabled() && wellTone.alpha() > 0) {
        return wellTone;
    }
    return KColorUtils::mix(surface, text, Big::AdwaitaMetrics::EntryFillMix);
}

//* A window without bars takes the bar's tone; a main window paints its own
//* tools area, which comes and goes with its bars.
bool takesTitleBarTone(const QWidget *widget)
{
    if (!widget || !widget->isWindow() || qobject_cast<const QMainWindow *>(widget) || (widget->windowFlags() & Qt::FramelessWindowHint)) {
        return false;
    }
    const auto type = widget->windowType();
    return type == Qt::Window || type == Qt::Dialog;
}

//* The menu bar and tool bars a window's layout opens with: its tools area.
QList<QWidget *> windowBars(const QWidget *window)
{
    QList<QWidget *> bars;
    const auto vLayout = qobject_cast<QVBoxLayout *>(window->layout());
    if (!vLayout) {
        return bars;
    }
    // A hidden bar keeps a geometry the layout no longer sets.
    if (vLayout->menuBar() && !vLayout->menuBar()->isHidden()) {
        bars.append(vLayout->menuBar());
    }
    for (int i = 0, count = vLayout->count(); i < count; i++) {
        const auto toolBar = qobject_cast<QToolBar *>(vLayout->itemAt(i)->widget());
        if (!toolBar) {
            break;
        }
        if (!toolBar->isHidden()) {
            bars.append(toolBar);
        }
    }
    return bars;
}

void updateTextSelectionPalette(QWidget *widget, bool focused)
{
    if (!usesTextSelectionPalette(widget)) {
        return;
    }

    QVariant originalPalette = widget->property(TextSelectionPaletteProperty);
    if (!originalPalette.isValid()) {
        originalPalette = widget->palette();
        widget->setProperty(TextSelectionPaletteProperty, originalPalette);
    }

    QPalette palette = originalPalette.value<QPalette>();
    const qreal opacity = focused ? Big::AdwaitaMetrics::TextSelectionAlpha : Big::AdwaitaMetrics::TextSelectionInactiveAlpha;
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        const auto sourceRole = focused ? Big::AccentRole : QPalette::Text;
        palette.setColor(group, QPalette::Highlight, KColorUtils::mix(palette.color(group, QPalette::Base), palette.color(group, sourceRole), opacity));
        palette.setColor(group, QPalette::HighlightedText, palette.color(group, QPalette::Text));
    }
    if (qobject_cast<const QLineEdit *>(widget)) {
        const QColor surface = widgetSurfaceColor(palette, widget);
        const QColor background = entryFill(surface, palette.color(QPalette::Active, QPalette::Text));
        const QColor placeholder = readableDimmedText(palette.color(QPalette::Active, QPalette::Text), background);
        palette.setColor(QPalette::Active, QPalette::Base, background);
        palette.setColor(QPalette::Inactive, QPalette::Base, background);
        palette.setColor(QPalette::Active, QPalette::PlaceholderText, placeholder);
        palette.setColor(QPalette::Inactive, QPalette::PlaceholderText, placeholder);
        const QColor disabledBackground = KColorUtils::mix(surface, background, Big::AdwaitaMetrics::DisabledOpacity);
        const QColor disabledText = KColorUtils::mix(surface, palette.color(QPalette::Active, QPalette::Text), Big::AdwaitaMetrics::DisabledOpacity);
        palette.setColor(QPalette::Disabled, QPalette::Base, disabledBackground);
        palette.setColor(QPalette::Disabled, QPalette::Text, disabledText);
        // The disabled text colour already carries the widget opacity. Dimming the
        // placeholder a second time makes disabled search fields unreadable.
        palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, disabledText);
    }
    setStylePalette(widget, palette);
}

QPalette buttonFramePalette(const QStyleOption *option, const QWidget *widget)
{
    QPalette palette(option->palette);

    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        palette.setColor(group, QPalette::Window, widgetSurfaceColor(palette, widget, group));
    }
    return palette;
}

//* A window button's glyph, drawn at whatever size is asked for, in the
//* palette's window text.
class WindowButtonIconEngine : public QIconEngine
{
public:
    WindowButtonIconEngine(Big::DecorationButtonType type, bool checked, const QPalette &palette)
        : _type(type)
        , _checked(checked)
        , _palette(palette)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        const QColor color = _palette.color(mode == QIcon::Disabled ? QPalette::Disabled : QPalette::Active, QPalette::WindowText);
        Big::paintWindowButtonGlyph(painter, rect, _type, _checked, color);
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        QPixmap pixmap(size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        paint(&painter, pixmap.rect(), mode, state);
        return pixmap;
    }

    QIconEngine *clone() const override
    {
        return new WindowButtonIconEngine(*this);
    }

private:
    Big::DecorationButtonType _type;
    bool _checked;
    QPalette _palette;
};

//* A button filled with the accent: the dialog's primary action, as GTK fills
//* a suggested-action button, and a checked button under the tonal look. Its
//* label and icons take the text that reads on the accent, whichever role
//* they are drawn in.
QPalette defaultButtonPalette(const QPalette &palette)
{
    QPalette accent(palette);
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        accent.setColor(group, QPalette::Button, palette.color(group, Big::AccentRole));
        accent.setColor(group, QPalette::ButtonText, Big::accentForeground(palette, group));
        accent.setColor(group, QPalette::WindowText, Big::accentForeground(palette, group));
    }
    return accent;
}

//* The Qt Quick button a qqc2-desktop-style item draws, if it is
//* highlighted: its Button.qml hands `highlighted` to the style as focus,
//* where GTK's suggested action takes the accent fill.
const QObject *highlightedQuickButton(const QStyleOption *option)
{
    const QObject *item = option->styleObject;
    const auto control = item ? item->property("control").value<QObject *>() : nullptr;
    return control && control->property("highlighted").toBool() ? control : nullptr;
}

//* A dialog's destructive answer, as Discard, wears libadwaita's destructive
//* fill under a white label, as GTK's destructive-action does.
bool isDestructiveDialogButton(const QWidget *widget)
{
    // A command link draws its own text, which keeps the window's colours.
    const auto button = qobject_cast<const QCommandLinkButton *>(widget) ? nullptr : qobject_cast<const QPushButton *>(widget);
    const auto box = button ? qobject_cast<const QDialogButtonBox *>(button->parentWidget()) : nullptr;
    return box && box->buttonRole(const_cast<QPushButton *>(button)) == QDialogButtonBox::DestructiveRole;
}

QPalette destructiveButtonPalette(const QPalette &palette)
{
    QPalette destructive(palette);
    const bool dark = KColorUtils::luma(palette.color(QPalette::Active, QPalette::Window)) < 0.5;
    const QColor fill = QColor::fromRgb(dark ? Big::AdwaitaMetrics::DestructiveDark : Big::AdwaitaMetrics::DestructiveLight);
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        destructive.setColor(group, QPalette::Button, fill);
        destructive.setColor(group, QPalette::ButtonText, Qt::white);
        destructive.setColor(group, QPalette::WindowText, Qt::white);
    }
    return destructive;
}

//* A flat toolbar button under the tonal look wears the button's face, and
//* its label and icons the button's text.
QPalette tonalToolBarButtonPalette(const QPalette &palette)
{
    QPalette tonal(palette);
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        tonal.setColor(group, QPalette::WindowText, palette.color(group, QPalette::ButtonText));
    }
    return tonal;
}

bool isDolphinStatusBarSpaceButton(const QWidget *widget)
{
    return widget && widget->parentWidget() && widget->parentWidget()->inherits("StatusBarSpaceInfo");
}

enum class ToolButtonMenuArrowStyle {
    None,
    InlineLarge,
    InlineSmall,
    SubControl,
};

ToolButtonMenuArrowStyle toolButtonMenuArrowStyle(const QStyleOption *option)
{
    const auto toolButtonOption = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (!toolButtonOption) {
        return ToolButtonMenuArrowStyle::None;
    }

    const bool hasPopupMenu(toolButtonOption->features & QStyleOptionToolButton::HasMenu
                            && toolButtonOption->features & QStyleOptionToolButton::MenuButtonPopup);
    const bool hasInlineIndicator(toolButtonOption->features & QStyleOptionToolButton::HasMenu && !hasPopupMenu);
    const bool hasDelayedMenu(hasInlineIndicator && toolButtonOption->features & QStyleOptionToolButton::PopupDelay);

    const bool hasIcon = !toolButtonOption->icon.isNull() || (toolButtonOption->features & QStyleOptionToolButton::Arrow);
    const bool iconOnly = toolButtonOption->toolButtonStyle == Qt::ToolButtonIconOnly || (toolButtonOption->text.isEmpty() && hasIcon);

    if (hasPopupMenu) {
        return ToolButtonMenuArrowStyle::SubControl;
    }

    if (hasDelayedMenu) {
        return ToolButtonMenuArrowStyle::InlineSmall;
    }

    if (hasInlineIndicator && !iconOnly) {
        return ToolButtonMenuArrowStyle::InlineLarge;
    }

    return ToolButtonMenuArrowStyle::None;
}

// Adwaita's knob is white in both schemes. HighlightedText is not: BigStyle's
// dark schemes write dark text on their light accent.
QColor sliderKnobColor(const QPalette &palette, bool active)
{
    const QColor white(Qt::white);
    return active ? white : KColorUtils::mix(palette.color(QPalette::Base), white, Big::AdwaitaMetrics::SliderSurfaceMix);
}
}

namespace Big
{

//______________________________________________________________
Style::Style()
    : _renderer(std::make_shared<Renderer>(StyleConfigData::self()->sharedConfig()))
    , _windowShadows(std::make_unique<WindowShadows>(_renderer))
    , _animations(std::make_unique<Animations>())
    , _mnemonics(std::make_unique<Mnemonics>())
    , _blurRegions(std::make_unique<BlurRegions>(_renderer))
    , _windowDrag(std::make_unique<WindowDrag>())
    , _frameShadowFactory(std::make_unique<FrameShadowFactory>())
    , _mdiWindowShadowFactory(std::make_unique<MdiWindowShadowFactory>())
    , _splitterFactory(std::make_unique<SplitterFactory>())
    , _toolsArea(std::make_unique<ToolsArea>(_renderer))
    , _tabBarData(std::make_unique<BigPrivate::TabBarData>())
#if BREEZE_HAVE_KSTYLE
    , SH_ArgbDndWindow(newStyleHint(QStringLiteral("SH_ArgbDndWindow")))
    , CE_CapacityBar(newControlElement(QStringLiteral("CE_CapacityBar")))
    , CE_IconButton(newControlElement(QStringLiteral("CE_IconButton")))
#endif
{
    // use DBus connection to update on breeze configuration change
    auto dbus = QDBusConnection::sessionBus();
    dbus.connect(QString(),
                 QStringLiteral("/BigQtThemeStyle"),
                 QStringLiteral("org.biglinux.BigQtTheme.Style"),
                 QStringLiteral("reparseConfiguration"),
                 this,
                 SLOT(configurationChanged()));

    dbus.connect(QString(),
                 QStringLiteral("/KGlobalSettings"),
                 QStringLiteral("org.kde.KGlobalSettings"),
                 QStringLiteral("notifyChange"),
                 this,
                 SLOT(configurationChanged()));

    // Window buttons draw the icon theme's symbolic icons, and the colours
    // and motion follow the portal's contrast and reduced motion.
    auto portal = PortalAppearance::self();
    AdwaitaMetrics::highContrastCache() = portal->highContrast();
    connect(portal, &PortalAppearance::highContrastChanged, this, [this, portal]() {
        setHighContrast(portal->highContrast());
    });
    connect(portal, &PortalAppearance::reducedMotionChanged, this, &Style::scheduleConfigurationReload);
    connect(portal, &PortalAppearance::iconThemeChanged, this, &Style::scheduleConfigurationReload);

    // The configuration reaches into the application, which a style made
    // before it waits for (polish(QApplication *)).
    if (qApp) {
        loadConfiguration();
    }
}

//______________________________________________________________
bool Style::reducedMotion() const
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    // Plasma's platform theme leaves Qt's preference empty; the portal fills in.
    return PortalAppearance::self()->reducedMotion()
        || QGuiApplication::styleHints()->accessibility()->motionPreference() == Qt::MotionPreference::ReducedMotion;
#else
    return PortalAppearance::self()->reducedMotion();
#endif
}

//______________________________________________________________
void Style::setHighContrast(bool on)
{
    if (AdwaitaMetrics::highContrastCache() == on) {
        return;
    }
    AdwaitaMetrics::highContrastCache() = on;
    scheduleConfigurationReload();
}

//______________________________________________________________
void Style::applyContrastPalette()
{
    // A palette set here replaces the platform theme's; turning high contrast
    // off hands the application back to it, or to the scheme it chose itself.
    const QString scheme = _renderer->contrastSchemePath();
    if (!scheme.isEmpty()) {
        _contrastPaletteSet = true;
        const QPalette palette = KColorScheme::createApplicationPalette(KSharedConfig::openConfig(scheme, KConfig::SimpleConfig));
        if (qApp->palette() != palette) {
            qApp->setPalette(palette);
        }
    } else if (_contrastPaletteSet) {
        _contrastPaletteSet = false;
        const QString own = qApp->property("KDE_COLOR_SCHEME_PATH").toString();
        qApp->setPalette(own.isEmpty() ? QPalette() : KColorScheme::createApplicationPalette(KSharedConfig::openConfig(own)));
    }
}

//______________________________________________________________
Style::~Style()
{
    if (qApp) {
        qApp->removeEventFilter(this);
    }
}

//______________________________________________________________
void Style::polish(QApplication *application)
{
    ParentStyleClass::polish(application);
    if (!_configurationLoaded) {
        loadConfiguration();
    }
    // The style watches every object through the application, so a widget
    // needs no filter of its own.
    application->removeEventFilter(this);
    application->installEventFilter(this);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    connect(application, &QApplication::paletteChanged, this, &Style::scheduleConfigurationReload, Qt::UniqueConnection);
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    connect(application->styleHints()->accessibility(),
            &QAccessibilityHints::motionPreferenceChanged,
            this,
            &Style::scheduleConfigurationReload,
            Qt::UniqueConnection);
#endif
}

//______________________________________________________________
void Style::unpolish(QApplication *application)
{
    application->removeEventFilter(this);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    disconnect(application, &QApplication::paletteChanged, this, &Style::scheduleConfigurationReload);
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    disconnect(application->styleHints()->accessibility(), &QAccessibilityHints::motionPreferenceChanged, this, &Style::scheduleConfigurationReload);
#endif
    ParentStyleClass::unpolish(application);
}

//______________________________________________________________
void Style::polish(QWidget *widget)
{
    if (!widget) {
        return;
    }

    // register widget to animations
    _animations->registerWidget(widget);
    _windowDrag->registerWidget(widget);
    _frameShadowFactory->registerWidget(widget, _renderer);
    _mdiWindowShadowFactory->registerWidget(widget);
    _windowShadows->registerWidget(widget);
    _splitterFactory->registerWidget(widget);

    // enable mouse over effects for all necessary widgets
    if (qobject_cast<QAbstractItemView *>(widget) || qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QCheckBox *>(widget)
        || qobject_cast<QComboBox *>(widget) || qobject_cast<QDial *>(widget) || qobject_cast<QLineEdit *>(widget) || qobject_cast<QPushButton *>(widget)
        || qobject_cast<QRadioButton *>(widget) || qobject_cast<QScrollBar *>(widget) || qobject_cast<QSlider *>(widget)
        || qobject_cast<QSplitterHandle *>(widget) || qobject_cast<QTabBar *>(widget) || qobject_cast<QTextEdit *>(widget)
        || qobject_cast<QToolButton *>(widget) || widget->inherits("KTextEditor::View")) {
        widget->setAttribute(Qt::WA_Hover);
    }

    if (auto spinBox = qobject_cast<QAbstractSpinBox *>(widget)) {
        updateSpinBoxEditorPalette(spinBox);
    }

    BigPrivate::updateTextSelectionPalette(widget, widget->hasFocus());

    if (widget->inherits("DolphinStatusBar")) {
        widget->setProperty(TranslucentPlaneProperty, true);
        BigPrivate::updateStatusBarPlane(widget, !showsThrough(widget));
    }

    if (qobject_cast<QCalendarWidget *>(widget) && widget->styleSheet().isEmpty() && widget->layout()) {
        if (!widget->property(CalendarFramePaletteProperty).isValid()) {
            widget->setProperty(CalendarFramePaletteProperty, widget->palette());
            widget->setProperty(CalendarFrameBackgroundRoleProperty, int(widget->backgroundRole()));
            widget->setProperty(CalendarFrameAutoFillProperty, widget->autoFillBackground());
            const QMargins margins = widget->layout()->contentsMargins();
            widget->setProperty(CalendarFrameMarginsProperty, QVariantList{margins.left(), margins.top(), margins.right(), margins.bottom()});
            widget->setProperty(CalendarFrameSpacingProperty, widget->layout()->spacing());
        }

        QPalette calendarPalette(widget->palette());
        for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            calendarPalette.setColor(
                group,
                QPalette::Mid,
                KColorUtils::mix(calendarPalette.color(group, QPalette::Base), calendarPalette.color(group, QPalette::Text), AdwaitaMetrics::BorderAlpha));
        }
        widget->setPalette(calendarPalette);
        widget->setBackgroundRole(QPalette::Mid);
        widget->setAutoFillBackground(true);
        widget->layout()->setContentsMargins(1, 1, 1, 1);
        widget->layout()->setSpacing(1);
    }

    if (widget->objectName() == QLatin1String(CalendarNavigationObjectName)) {
        if (!widget->property(CalendarBackgroundRoleProperty).isValid()) {
            widget->setProperty(CalendarBackgroundRoleProperty, int(widget->backgroundRole()));
            widget->setProperty(CalendarForegroundRoleProperty, int(widget->foregroundRole()));
        }
        widget->setBackgroundRole(QPalette::Base);
        widget->setForegroundRole(QPalette::Text);
    }
    // enforce translucency for drag and drop window
    if (widget->testAttribute(Qt::WA_X11NetWmWindowTypeDND) && _renderer->compositingActive()) {
        setTranslucentBackground(widget);
        widget->clearMask();
    }

    // A window lets the desktop through only with an alpha channel from its
    // creation, so one already shown stays opaque until reopened.
    if ((qobject_cast<QMainWindow *>(widget) || qobject_cast<QDialog *>(widget)) && widget->isWindow() && AdwaitaMetrics::windowsTakeAlphaChannel()
        && _renderer->compositingActive() && !widget->testAttribute(Qt::WA_WState_Created)) {
        setTranslucentBackground(widget);
    }

    // scrollarea polishing is somewhat complex. It is moved to a dedicated method
    polishScrollArea(qobject_cast<QAbstractScrollArea *>(widget));

    if (auto itemView = qobject_cast<QAbstractItemView *>(widget)) {
        // enable mouse over effects in the viewport of the itemview
        itemView->viewport()->setAttribute(Qt::WA_Hover);

    } else if (auto groupBox = qobject_cast<QGroupBox *>(widget)) {
        // checkable group boxes
        if (groupBox->isCheckable()) {
            groupBox->setAttribute(Qt::WA_Hover);
        }

    } else if (qobject_cast<QAbstractButton *>(widget) && qobject_cast<QDockWidget *>(widget->parent())) {
        widget->setAttribute(Qt::WA_Hover);

    } else if (qobject_cast<QAbstractButton *>(widget) && qobject_cast<QToolBox *>(widget->parent())) {
        widget->setAttribute(Qt::WA_Hover);
#if KGUIADDONS_VERSION < QT_VERSION_CHECK(6, 4, 0)
    } else if (qobject_cast<QFrame *>(widget) && widget->parent() && widget->parent()->inherits("KTitleWidget")) {
        // Using available KGuiAddons version as reference, assuming KF6 modules all same version
        // With KWidgetsAddons >= 6.4 the child QFrame is gone and all children default to sutoFillBackground == false.
        widget->setAutoFillBackground(false);
#endif
    }

    if (qobject_cast<QScrollBar *>(widget)) {
        // remove opaque painting for scrollbars
        widget->setAttribute(Qt::WA_OpaquePaintEvent, false);

    } else if (widget->parent() && widget->parent()->inherits("QComboBoxListView")) {
        widget->setAutoFillBackground(false);

    } else if (auto toolButton = qobject_cast<QToolButton *>(widget)) {
        if (BigPrivate::isEntryActionButton(widget) && !toolButton->graphicsEffect()) {
            auto effect = new QGraphicsOpacityEffect(toolButton);
            effect->setOpacity(AdwaitaMetrics::EntryIconOpacity);
            toolButton->setProperty(EntryActionEffectProperty, QVariant::fromValue(static_cast<QObject *>(effect)));
            connect(effect, &QObject::destroyed, toolButton, [toolButton]() {
                toolButton->setProperty(EntryActionEffectProperty, QVariant());
            });
            toolButton->setGraphicsEffect(effect);
        }
        if (toolButton->autoRaise()) {
            // for flat toolbuttons, adjust foreground and background role accordingly
            widget->setBackgroundRole(QPalette::NoRole);
            widget->setForegroundRole(QPalette::WindowText);
        }

        if (widget->parentWidget() && widget->parentWidget()->parentWidget() && widget->parentWidget()->parentWidget()->inherits("Gwenview::SideBarGroup")) {
            widget->setProperty(PropertyNames::toolButtonAlignment, Qt::AlignLeft);
        }

    } else if (qobject_cast<QDockWidget *>(widget)) {
        setTranslucentBackground(widget);
        widget->setAutoFillBackground(false);
        if (!widget->property(BarContentsMarginsProperty).isValid()) {
            const QMargins margins = widget->contentsMargins();
            widget->setProperty(BarContentsMarginsProperty, QVariantList{margins.left(), margins.top(), margins.right(), margins.bottom()});
        }
        widget->setContentsMargins({});

    } else if (qobject_cast<QMdiSubWindow *>(widget)) {
        widget->setAutoFillBackground(false);

    } else if (qobject_cast<QToolBox *>(widget)) {
        widget->setBackgroundRole(QPalette::NoRole);
        widget->setAutoFillBackground(false);

    } else if (widget->parentWidget() && widget->parentWidget()->parentWidget()
               && qobject_cast<QToolBox *>(widget->parentWidget()->parentWidget()->parentWidget())) {
        widget->setBackgroundRole(QPalette::NoRole);
        widget->setAutoFillBackground(false);
        widget->parentWidget()->setAutoFillBackground(false);

    } else if (qobject_cast<QMenu *>(widget)) {
        setTranslucentBackground(widget);

        if (_renderer->hasAlphaChannel(widget) && AdwaitaMetrics::menuOpacity() < 1.0) {
            _blurRegions->registerWidget(widget->window());
        }

    } else if (auto comboBox = qobject_cast<QComboBox *>(widget)) {
        auto itemView(comboBox->view());
        if (itemView && !itemView->property(ComboPopupMinimumWidthProperty).isValid()) {
            itemView->setProperty(ComboPopupMinimumWidthProperty, itemView->minimumWidth());
            itemView->setMinimumWidth(qMax(itemView->minimumWidth(), AdwaitaMetrics::PopoverMinimumWidth));
        }
        if (!hasParent(widget, "QWebView")) {
            if (itemView && itemView->itemDelegate() && itemView->itemDelegate()->inherits("QComboBoxDelegate")) {
                itemView->setItemDelegate(new BigPrivate::ComboBoxItemDelegate(itemView));
            }
        }

    } else if (widget->inherits("QComboBoxPrivateContainer")) {
        setTranslucentBackground(widget);

    } else if (widget->inherits("QTipLabel")) {
        setTranslucentBackground(widget);

    } else if (widget->inherits("KMultiTabBar")) {
        enum class Position {
            Left,
            Right,
            Top,
            Bottom,
        };

        const Position position = static_cast<Position>(widget->property("position").toInt());
        const auto splitterWidth = Metrics::Splitter_SplitterWidth;

        int left = 0, right = 0;
        if ((position == Position::Left && widget->layoutDirection() == Qt::LeftToRight)
            || (position == Position::Right && widget->layoutDirection() == Qt::RightToLeft)) {
            right += splitterWidth;
        } else if ((position == Position::Right && widget->layoutDirection() == Qt::LeftToRight)
                   || (position == Position::Left && widget->layoutDirection() == Qt::RightToLeft)) {
            left += splitterWidth;
        }
        if (!widget->property(BarContentsMarginsProperty).isValid()) {
            const QMargins margins = widget->contentsMargins();
            widget->setProperty(BarContentsMarginsProperty, QVariantList{margins.left(), margins.top(), margins.right(), margins.bottom()});
        }
        widget->setContentsMargins(left, splitterWidth, right, splitterWidth);

    } else if (qobject_cast<QMainWindow *>(widget)) {
        widget->setAttribute(Qt::WA_StyledBackground);
    } else if (qobject_cast<QDialog *>(widget)) {
        widget->setAttribute(Qt::WA_StyledBackground);
    } else if (auto pushButton = qobject_cast<QPushButton *>(widget); pushButton && !qobject_cast<QCommandLinkButton *>(widget)) {
        QDialog *dialog = nullptr;
        for (auto p = pushButton->parentWidget(); p && !dialog; p = p->parentWidget()) {
            dialog = qobject_cast<QDialog *>(p);
            if (p->isWindow()) {
                break;
            }
        }
        // Internally, QPushButton::autoDefault can be explicitly on,
        // explicitly off, or automatic (enabled if in a QDialog).
        // If autoDefault is explicitly on and not in a dialog,
        // or on/automatic in a dialog and has a QDialogButtonBox parent,
        // explicitly enable autoDefault, else explicitly disable autoDefault.
        bool autoDefaultNoDialog = pushButton->autoDefault() && !dialog;
        bool autoDefaultInDialog = pushButton->autoDefault() && dialog;
        auto dialogButtonBox = qobject_cast<QDialogButtonBox *>(pushButton->parent());
        if (!pushButton->property(PushButtonAutoDefaultProperty).isValid()) {
            pushButton->setProperty(PushButtonAutoDefaultProperty, pushButton->autoDefault());
        }
        pushButton->setAutoDefault(autoDefaultNoDialog || (autoDefaultInDialog && dialogButtonBox));
    }
    if (_toolsArea->hasHeaderColors()) {
        // style TitleWidget and Search KPageView to look the same as KDE System Settings
        if (widget->objectName() == QLatin1String("KPageView::TitleWidget")) {
            widget->setAutoFillBackground(true);
            widget->setPalette(_toolsArea->palette());
        } else if (widget->objectName() == QLatin1String("KPageView::Search")) {
            widget->setBackgroundRole(QPalette::Window);
            widget->setPalette(_toolsArea->palette());
        }
    }

    // base class polishing
    ParentStyleClass::polish(widget);

    // The base style may replace widget palettes while polishing. Reapply the
    // per-window tools palette after it has finished.
    _toolsArea->registerWidget(widget);
}

//______________________________________________________________
void Style::polishScrollArea(QAbstractScrollArea *scrollArea)
{
    // check argument
    if (!scrollArea) {
        return;
    }

    // enable mouse over effect in sunken scrollareas that support focus
    if (scrollArea->frameShadow() == QFrame::Sunken && scrollArea->focusPolicy() & Qt::StrongFocus) {
        scrollArea->setAttribute(Qt::WA_Hover);
    }

    if (scrollArea->viewport() && scrollArea->inherits("KItemListContainer")) {
        if (scrollArea->frameShape() == QFrame::NoFrame) {
            scrollArea->viewport()->setBackgroundRole(QPalette::Base);
            scrollArea->viewport()->setForegroundRole(QPalette::Text);
        }
        // Dolphin reads its items' palette from the viewport, a QGraphicsView.
        scrollArea->viewport()->setProperty(ItemListPaletteProperty, true);
        BigPrivate::updateItemListPalette(scrollArea->viewport());
    }

    if (BigPrivate::isLayoutCardView(scrollArea)) {
        BigPrivate::clearLayoutCardView(scrollArea);
    }
    scrollArea->setProperty(TranslucentPlaneProperty, true);
    BigPrivate::updateTranslucentViewport(scrollArea, showsThrough(scrollArea));

    // Side panels are flat.
    const bool isKFilePlacesView = scrollArea->inherits("KFilePlacesView");
    if (scrollArea->inherits("KDEPrivate::KPageListView") || scrollArea->inherits("KDEPrivate::KPageTreeView") || (isKFilePlacesView)) {
        if (isKFilePlacesView && !scrollArea->property(SidePanelViewOwnedProperty).isValid()) {
            scrollArea->setProperty(SidePanelViewOwnedProperty, true);
            const QVariant sidePanelView = scrollArea->property(PropertyNames::sidePanelView);
            if (sidePanelView.isValid()) {
                scrollArea->setProperty(SidePanelViewValueProperty, sidePanelView);
            }
        }
        scrollArea->setProperty(PropertyNames::sidePanelView, true);
    }

    // for all side view panels, unbold font (design choice)
    if (scrollArea->property(PropertyNames::sidePanelView).toBool()) {
        // upbold list font
        if (isKFilePlacesView && !scrollArea->property(SidePanelFontProperty).isValid()) {
            scrollArea->setProperty(SidePanelFontProperty, scrollArea->font());
        }
        auto font(scrollArea->font());
        font.setBold(false);
        scrollArea->setFont(font);

        if (!scrollArea->property(SidePanelFrameShapeProperty).isValid()) {
            scrollArea->setProperty(SidePanelFrameShapeProperty, int(scrollArea->frameShape()));
        }
        scrollArea->setFrameShape(QFrame::NoFrame);
        QVariant originalPalette = scrollArea->property(SidePanelPaletteProperty);
        if (!originalPalette.isValid()) {
            originalPalette = scrollArea->palette();
            scrollArea->setProperty(SidePanelPaletteProperty, originalPalette);
        }

        QPalette palette = originalPalette.value<QPalette>();
        for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            palette.setColor(group, QPalette::HighlightedText, palette.color(QPalette::Active, QPalette::WindowText));
        }
        if (isKFilePlacesView) {
            for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
                palette.setColor(group,
                                 QPalette::Window,
                                 BigPrivate::placesSectionTitleWindow(palette.color(group, QPalette::WindowText),
                                                                      palette.color(group, QPalette::Window),
                                                                      _toolsArea->palette().color(group, QPalette::Window)));
            }
        }
        BigPrivate::setStylePalette(scrollArea, palette);
    }

    // disable autofill background for flat (== NoFrame) scrollareas, with QPalette::Window as a background
    // this fixes flat scrollareas placed in a tinted widget, such as groupboxes, tabwidgets or framed dock-widgets
    if (!(scrollArea->frameShape() == QFrame::NoFrame || scrollArea->backgroundRole() == QPalette::Window)) {
        return;
    }

    // get viewport and check background role
    auto viewport(scrollArea->viewport());
    if (!(viewport && viewport->backgroundRole() == QPalette::Window)) {
        return;
    }

    // change viewport autoFill background.
    // do the same for all children if the background role is QPalette::Window
    const bool ownsAdwaitaSidePanelState = scrollArea->property(SidePanelFrameShapeProperty).isValid();
    if (ownsAdwaitaSidePanelState && !viewport->property(SidePanelAutoFillProperty).isValid()) {
        viewport->setProperty(SidePanelAutoFillProperty, viewport->autoFillBackground());
    }
    viewport->setAutoFillBackground(false);
    const QList<QWidget *> children(viewport->findChildren<QWidget *>());
    for (QWidget *child : children) {
        if (child->parent() == viewport && child->backgroundRole() == QPalette::Window) {
            if (ownsAdwaitaSidePanelState && !child->property(SidePanelAutoFillProperty).isValid()) {
                child->setProperty(SidePanelAutoFillProperty, child->autoFillBackground());
            }
            child->setAutoFillBackground(false);
        }
    }

    /*
    QTreeView animates expanding/collapsing branches. It paints them into a
    temp pixmap whose background is unconditionally filled with the palette's
    *base* color which is usually different from the window's color
    cf. QTreeViewPrivate::renderTreeToPixmapForAnimation()
    */
    if (auto treeView = qobject_cast<QTreeView *>(scrollArea)) {
        if (treeView->isAnimated()) {
            QPalette pal(treeView->palette());
            pal.setColor(QPalette::Active, QPalette::Base, treeView->palette().color(treeView->backgroundRole()));
            treeView->setPalette(pal);
        }
    }
}

//_______________________________________________________________
void Style::updateSpinBoxEditorPalette(QAbstractSpinBox *spinBox) const
{
    if (!spinBox) {
        return;
    }

    auto editor = spinBox->findChild<QLineEdit *>(QString(), Qt::FindDirectChildrenOnly);
    if (!editor) {
        return;
    }

    QVariant originalPalette = editor->property(SpinBoxEditorPaletteProperty);

    if (!originalPalette.isValid()) {
        originalPalette = editor->palette();
        editor->setProperty(SpinBoxEditorPaletteProperty, originalPalette);
    }

    QPalette editorPalette = originalPalette.value<QPalette>();
    const QPalette &spinBoxPalette = spinBox->palette();
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
        const QColor surface = BigPrivate::widgetSurfaceColor(spinBoxPalette, spinBox, group);
        const QColor background = spinBox->hasFrame() ? BigPrivate::entryFill(surface, spinBoxPalette.color(group, QPalette::Text)) : surface;
        editorPalette.setColor(group, QPalette::Base, background);
    }
    const QColor disabledSurface = BigPrivate::widgetSurfaceColor(spinBoxPalette, spinBox);
    const QColor activeBackground = editorPalette.color(QPalette::Active, QPalette::Base);
    editorPalette.setColor(QPalette::Disabled, QPalette::Base, KColorUtils::mix(disabledSurface, activeBackground, AdwaitaMetrics::DisabledOpacity));
    editorPalette.setColor(QPalette::Disabled,
                           QPalette::Text,
                           KColorUtils::mix(disabledSurface, spinBoxPalette.color(QPalette::Active, QPalette::Text), AdwaitaMetrics::DisabledOpacity));
    BigPrivate::setStylePalette(editor, editorPalette);
}

//_______________________________________________________________
void Style::unpolish(QWidget *widget)
{
    const QVariant sidePanelFrameShape = widget->property(SidePanelFrameShapeProperty);
    if (sidePanelFrameShape.isValid()) {
        if (auto scrollArea = qobject_cast<QAbstractScrollArea *>(widget)) {
            scrollArea->setFrameShape(static_cast<QFrame::Shape>(sidePanelFrameShape.toInt()));
        }
        widget->setProperty(SidePanelFrameShapeProperty, QVariant());
    }

    if (widget->inherits("DolphinStatusBar")) {
        BigPrivate::updateStatusBarPlane(widget, false);
    }
    if (auto scrollArea = qobject_cast<QAbstractScrollArea *>(widget)) {
        BigPrivate::updateTranslucentViewport(scrollArea, false);
    }
    widget->setProperty(TranslucentPlaneProperty, QVariant());

    if (widget->property(ItemListPaletteProperty).toBool()) {
        // Dolphin sets no palette of its own on the view or its scene: both
        // inherit again.
        BigPrivate::setStylePalette(widget, QPalette());
        if (const auto graphicsView = qobject_cast<QGraphicsView *>(widget); graphicsView && graphicsView->scene()) {
            graphicsView->scene()->setPalette(QPalette());
        }
        widget->setProperty(ItemListPaletteProperty, QVariant());
    }

    if (const QVariant tonePalette = widget->property(TitleBarTonePaletteProperty); tonePalette.isValid()) {
        BigPrivate::setStylePalette(widget, tonePalette.value<QPalette>());
        widget->setProperty(TitleBarTonePaletteProperty, QVariant());
    }

    const QVariant sidePanelPalette = widget->property(SidePanelPaletteProperty);
    if (sidePanelPalette.isValid()) {
        BigPrivate::setStylePalette(widget, sidePanelPalette.value<QPalette>());
        widget->setProperty(SidePanelPaletteProperty, QVariant());
    }

    if (widget->property(SidePanelViewOwnedProperty).toBool()) {
        const QVariant sidePanelView = widget->property(SidePanelViewValueProperty);
        widget->setProperty(PropertyNames::sidePanelView, sidePanelView);
        widget->setProperty(SidePanelViewOwnedProperty, QVariant());
        widget->setProperty(SidePanelViewValueProperty, QVariant());
    }

    const QVariant sidePanelFont = widget->property(SidePanelFontProperty);
    if (sidePanelFont.isValid()) {
        widget->setFont(sidePanelFont.value<QFont>());
        widget->setProperty(SidePanelFontProperty, QVariant());
    }

    if (auto scrollArea = qobject_cast<QAbstractScrollArea *>(widget)) {
        const auto restoreAutoFill = [](QWidget *target) {
            const QVariant autoFill = target->property(SidePanelAutoFillProperty);
            if (autoFill.isValid()) {
                target->setAutoFillBackground(autoFill.toBool());
                target->setProperty(SidePanelAutoFillProperty, QVariant());
            }
        };
        if (auto viewport = scrollArea->viewport()) {
            restoreAutoFill(viewport);
            const auto children = viewport->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
            for (QWidget *child : children) {
                restoreAutoFill(child);
            }
        }
    }

    const QVariant calendarFramePalette = widget->property(CalendarFramePaletteProperty);
    if (calendarFramePalette.isValid()) {
        widget->setPalette(calendarFramePalette.value<QPalette>());
        widget->setBackgroundRole(static_cast<QPalette::ColorRole>(widget->property(CalendarFrameBackgroundRoleProperty).toInt()));
        widget->setAutoFillBackground(widget->property(CalendarFrameAutoFillProperty).toBool());
        if (widget->layout()) {
            const QVariantList margins = widget->property(CalendarFrameMarginsProperty).toList();
            if (margins.size() == 4) {
                widget->layout()->setContentsMargins(margins[0].toInt(), margins[1].toInt(), margins[2].toInt(), margins[3].toInt());
            }
            widget->layout()->setSpacing(widget->property(CalendarFrameSpacingProperty).toInt());
        }
        widget->setProperty(CalendarFramePaletteProperty, QVariant());
        widget->setProperty(CalendarFrameBackgroundRoleProperty, QVariant());
        widget->setProperty(CalendarFrameAutoFillProperty, QVariant());
        widget->setProperty(CalendarFrameMarginsProperty, QVariant());
        widget->setProperty(CalendarFrameSpacingProperty, QVariant());
    }

    const QVariant textSelectionPalette = widget->property(TextSelectionPaletteProperty);
    if (textSelectionPalette.isValid()) {
        BigPrivate::setStylePalette(widget, textSelectionPalette.value<QPalette>());
        widget->setProperty(TextSelectionPaletteProperty, QVariant());
    }

    const auto entryActionEffect = widget->property(EntryActionEffectProperty).value<QObject *>();
    if (entryActionEffect && widget->graphicsEffect() == entryActionEffect) {
        widget->setGraphicsEffect(nullptr);
        widget->removeEventFilter(this);
    }

    if (widget->property(ButtonVisualFocusProperty).isValid()) {
        widget->setProperty(ButtonVisualFocusProperty, QVariant());
    }
    if (widget->property(TabVisualFocusProperty).isValid()) {
        widget->setProperty(TabVisualFocusProperty, QVariant());
    }
    if (widget->property(SliderVisualFocusProperty).isValid()) {
        widget->setProperty(SliderVisualFocusProperty, QVariant());
    }
    if (widget->property(DialVisualFocusProperty).isValid()) {
        widget->setProperty(DialVisualFocusProperty, QVariant());
    }
    if (widget->property(GroupBoxVisualFocusProperty).isValid()) {
        widget->setProperty(GroupBoxVisualFocusProperty, QVariant());
    }
    if (widget->property(ItemViewHoveredIndexProperty).isValid()) {
        widget->setProperty(ItemViewHoveredIndexProperty, QVariant());
    }

    if (auto spinBox = qobject_cast<QAbstractSpinBox *>(widget)) {
        if (auto editor = spinBox->findChild<QLineEdit *>(QString(), Qt::FindDirectChildrenOnly)) {
            const QVariant originalPalette = editor->property(SpinBoxEditorPaletteProperty);
            if (originalPalette.isValid()) {
                BigPrivate::setStylePalette(editor, originalPalette.value<QPalette>());
                editor->setProperty(SpinBoxEditorPaletteProperty, QVariant());
            }
        }
    }

    if (auto comboBox = qobject_cast<QComboBox *>(widget)) {
        if (auto itemView = comboBox->view()) {
            const QVariant originalMinimumWidth = itemView->property(ComboPopupMinimumWidthProperty);
            if (originalMinimumWidth.isValid()) {
                itemView->setMinimumWidth(originalMinimumWidth.toInt());
                itemView->setProperty(ComboPopupMinimumWidthProperty, QVariant());
            }
            auto delegate = dynamic_cast<BigPrivate::ComboBoxItemDelegate *>(itemView->itemDelegate());
            if (delegate && delegate->proxy()) {
                itemView->setItemDelegate(delegate->proxy());
                delete delegate;
            }
        }
    }

    // A button's automatic default is lost to the explicit value it had.
    const QVariant autoDefault = widget->property(PushButtonAutoDefaultProperty);
    if (autoDefault.isValid()) {
        static_cast<QPushButton *>(widget)->setAutoDefault(autoDefault.toBool());
        widget->setProperty(PushButtonAutoDefaultProperty, QVariant());
    }

    const QVariantList barContentsMargins = widget->property(BarContentsMarginsProperty).toList();
    if (barContentsMargins.size() == 4) {
        widget->setContentsMargins(barContentsMargins[0].toInt(), barContentsMargins[1].toInt(), barContentsMargins[2].toInt(), barContentsMargins[3].toInt());
        widget->setProperty(BarContentsMarginsProperty, QVariant());
    }

    const QVariant calendarBackgroundRole = widget->property(CalendarBackgroundRoleProperty);
    if (calendarBackgroundRole.isValid()) {
        widget->setBackgroundRole(static_cast<QPalette::ColorRole>(calendarBackgroundRole.toInt()));
        widget->setForegroundRole(static_cast<QPalette::ColorRole>(widget->property(CalendarForegroundRoleProperty).toInt()));
        widget->setProperty(CalendarBackgroundRoleProperty, QVariant());
        widget->setProperty(CalendarForegroundRoleProperty, QVariant());
    }

    restoreBackground(widget);

    const QVariant dockMask = widget->property(DockMaskProperty);
    if (dockMask.isValid()) {
        const QRegion originalMask = dockMask.value<QRegion>();
        if (originalMask.isEmpty()) {
            widget->clearMask();
        } else {
            widget->setMask(originalMask);
        }
        widget->setProperty(DockMaskProperty, QVariant());
    }

    // register widget to animations
    _animations->unregisterWidget(widget);
    _frameShadowFactory->unregisterWidget(widget);
    _mdiWindowShadowFactory->unregisterWidget(widget);
    _windowShadows->unregisterWidget(widget);
    _windowDrag->unregisterWidget(widget);
    _splitterFactory->unregisterWidget(widget);
    _blurRegions->unregisterWidget(widget);
    _toolsArea->unregisterWidget(widget);

    // remove event filter
    if (qobject_cast<QAbstractButton *>(widget) || widget->isWindow() || qobject_cast<QComboBox *>(widget) || qobject_cast<QTabBar *>(widget)
        || qobject_cast<QSlider *>(widget) || qobject_cast<QDial *>(widget) || qobject_cast<QGroupBox *>(widget) || qobject_cast<QAbstractScrollArea *>(widget)
        || qobject_cast<QDockWidget *>(widget) || qobject_cast<QMdiSubWindow *>(widget) || widget->inherits("QComboBoxPrivateContainer")) {
        widget->removeEventFilter(this);
    }

    ParentStyleClass::unpolish(widget);
}

/// Find direct parent layout as the parentWidget()->layout() might not be
/// the direct parent layout but just a parent layout.
QLayout *findParentLayout(const QWidget *widget)
{
    if (!widget->parentWidget()) {
        return nullptr;
    }

    auto layout = widget->parentWidget()->layout();
    if (!layout) {
        return nullptr;
    }

    if (layout->indexOf(const_cast<QWidget *>(widget)) > -1) {
        return layout;
    }

    QList<QObject *> children = layout->children();

    while (!children.isEmpty()) {
        layout = qobject_cast<QLayout *>(children.takeFirst());
        if (!layout) {
            continue;
        }

        if (layout->indexOf(const_cast<QWidget *>(widget)) > -1) {
            return layout;
        }
        children += layout->children();
    }

    return nullptr;
}

//______________________________________________________________
int Style::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    // handle special cases
    switch (metric) {
    case PM_MenuHMargin:
        return AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuMargin : AdwaitaMetrics::MenuMargin;
    case PM_TextCursorWidth:
        return AdwaitaMetrics::highContrast() ? AdwaitaMetrics::HighContrastCaretWidth : ParentStyleClass::pixelMetric(metric, option, widget);
    case PM_MenuVMargin:
        return AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuVerticalMargin : AdwaitaMetrics::MenuMargin;

#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)
    case PM_LineEditIconSize:
        return AdwaitaMetrics::EntryIconSize;
    case PM_LineEditIconMargin:
        return AdwaitaMetrics::EntryIconMargin;
#endif

    // small icon size
    case PM_SmallIconSize: {
        return ParentStyleClass::pixelMetric(metric, option, widget);
    }

    // frame width
    case PM_DefaultFrameWidth: {
        const auto isControl = isQtQuickControl(option);
        if (!widget && !isControl) {
            return 0;
        }
        if (qobject_cast<const QMenu *>(widget)) {
            return Metrics::Menu_FrameWidth;
        }
        if (qobject_cast<const QLineEdit *>(widget)) {
            // Programs draw their own marks this thick, such as VirtualBox's
            // error outline; the text's inset is LineEdit_FrameWidth, applied in
            // lineEditContentsRect() and lineEditSizeFromContents().
            return Metrics::Frame_FrameWidth;
        } else if (isControl) {
            const QString &elementType = option->styleObject->property("elementType").toString();
            if (elementType == QLatin1String("edit") || elementType == QLatin1String("spinbox")) {
                return Metrics::LineEdit_FrameWidth;
            } else if (elementType == QLatin1String("combobox")) {
                return Metrics::ComboBox_FrameWidth;
            }

            return Metrics::Frame_FrameWidth;
        }

        const auto forceFrame = widget->property(PropertyNames::forceFrame);
        if (forceFrame.isValid() && !forceFrame.toBool()) {
            return 0;
        }
        if ((forceFrame.isValid() && forceFrame.toBool()) || widget->property(PropertyNames::bordersSides).isValid()) {
            return Metrics::Frame_FrameWidth;
        }

        if (qobject_cast<const QAbstractScrollArea *>(widget)) {
            auto layout = findParentLayout(widget);

            if (!layout) {
                if (widget->parentWidget() && widget->parentWidget()->layout()) {
                    layout = widget->parentWidget()->layout();
                }
            }

            if (layout) {
                if (layout->inherits("QDockWidgetLayout") || layout->inherits("QMainWindowLayout") || qobject_cast<const QStackedLayout *>(layout)) {
                    return 0;
                }

                if (auto grid = qobject_cast<const QGridLayout *>(layout)) {
                    if (grid->horizontalSpacing() > 0 || grid->verticalSpacing() > 0) {
                        return Metrics::Frame_FrameWidth;
                    }
                }

                // Add frame when scroll area is in a layout with more than an item and the
                // layout has some spacing.
                if (layout->spacing() > 0 && layout->count() > 1) {
                    return Metrics::Frame_FrameWidth;
                }
            }
        }

        if (qobject_cast<const QTabWidget *>(widget) || qobject_cast<const QTextBrowser *>(widget)) {
            return Metrics::Frame_FrameWidth;
        }

        // fallback
        return 0;
    }

    case PM_ComboBoxFrameWidth: {
        const auto comboBoxOption(qstyleoption_cast<const QStyleOptionComboBox *>(option));
        return comboBoxOption && comboBoxOption->editable ? Metrics::LineEdit_FrameWidth : Metrics::ComboBox_FrameWidth;
    }

    case PM_SpinBoxFrameWidth:
        return Metrics::SpinBox_FrameWidth;
    case PM_ToolBarFrameWidth:
        return Metrics::ToolBar_FrameWidth;
    case PM_ToolTipLabelFrameWidth:
        return AdwaitaMetrics::ToolTipFrameWidth;

    case PM_FocusFrameVMargin:
    case PM_FocusFrameHMargin:
        return 2;

    // layout
    case PM_LayoutLeftMargin:
    case PM_LayoutTopMargin:
    case PM_LayoutRightMargin:
    case PM_LayoutBottomMargin: {
        /*
         * use either Child margin or TopLevel margin,
         * depending on  widget type
         */
        if ((option && (option->state & QStyle::State_Window)) || (widget && widget->isWindow())) {
            return Metrics::Layout_TopLevelMarginWidth;
        } else if (widget && widget->inherits("KPageView")) {
            return 0;
        } else {
            return Metrics::Layout_ChildMarginWidth;
        }
    }

    case PM_LayoutHorizontalSpacing:
        return Metrics::Layout_DefaultSpacing;
    case PM_LayoutVerticalSpacing:
        return Metrics::Layout_DefaultSpacing;

    // buttons
    case PM_ButtonMargin: {
        // needs special case for kcalc buttons, to prevent the application to set too small margins
        if (widget && widget->inherits("KCalcButton")) {
            return Metrics::Button_MarginWidth + 4;
        } else {
            return Metrics::Button_MarginWidth;
        }
    }

    case PM_ButtonDefaultIndicator:
        return 0;
    case PM_ButtonShiftHorizontal:
        return 0;
    case PM_ButtonShiftVertical:
        return 0;

    // menubars
    case PM_MenuBarPanelWidth:
        return 0;
    case PM_MenuBarHMargin:
        return 0;
    case PM_MenuBarVMargin:
        return 0;
    case PM_MenuBarItemSpacing:
        return 0;
    case PM_MenuDesktopFrameWidth:
        return 0;

    // menu buttons
    case PM_MenuButtonIndicator:
        return Metrics::MenuButton_IndicatorWidth;

    // toolbars
    case PM_ToolBarHandleExtent:
        return Metrics::ToolBar_HandleExtent;
    case PM_ToolBarSeparatorExtent:
        return Metrics::ToolBar_SeparatorWidth;
    case PM_ToolBarExtensionExtent:
        return pixelMetric(PM_SmallIconSize, option, widget) + 2 * Metrics::ToolButton_MarginWidth;

    case PM_ToolBarItemMargin:
        return AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactToolBarMargin : Metrics::ToolBar_ItemMargin;
    case PM_ToolBarItemSpacing:
        if (AdwaitaMetrics::isAdwaitaCompactMode()) {
            return AdwaitaMetrics::CompactToolBarSpacing;
        }
        return AdwaitaMetrics::raisedRoom() ? AdwaitaMetrics::RaisedToolBarSpacing : AdwaitaMetrics::ToolBarSpacing;

    // tabbars
    case PM_TabBarTabShiftVertical:
        return 0;
    case PM_TabBarTabShiftHorizontal:
        return 0;
    case PM_TabBarTabOverlap:
        return Metrics::TabBar_TabOverlap;
    case PM_TabBarBaseOverlap:
        return Metrics::TabBar_BaseOverlap;
    case PM_TabBarTabHSpace:
        return 2 * AdwaitaMetrics::TabHorizontalPadding;
    case PM_TabBarTabVSpace:
        return 2 * Metrics::TabBar_TabMarginHeight;
    case PM_TabCloseIndicatorWidth:
    case PM_TabCloseIndicatorHeight:
        return AdwaitaMetrics::TabCloseButtonExtent;

    // scrollbars
    case PM_ScrollBarExtent:
        return AdwaitaMetrics::scrollBarSizes().extent;
    case PM_ScrollBarSliderMin:
        return AdwaitaMetrics::scrollBarSizes().minSliderLength;

    // title bar
    case PM_TitleBarHeight:
        return AdwaitaMetrics::ControlHeight;

    // sliders
    case PM_SliderThickness:
        return Metrics::Slider_ControlThickness;
    case PM_SliderControlThickness:
        return Metrics::Slider_ControlThickness;
    case PM_SliderLength:
        return Metrics::Slider_ControlThickness;

    // checkboxes and radio buttons
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return Metrics::CheckBox_Size;

    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing:
        return Metrics::CheckBox_ItemSpacing;

    // list headers
    case PM_HeaderMarkSize:
        return Metrics::Header_ArrowSize;
    case PM_HeaderMargin:
        return Metrics::Header_MarginWidth;

    // dock widget
    // return 0 here, since frame is handled directly in polish
    case PM_DockWidgetFrameWidth:
        return 0;
    case PM_DockWidgetTitleMargin:
        return Metrics::Frame_FrameWidth;
    case PM_DockWidgetTitleBarButtonMargin:
        return AdwaitaMetrics::DockTitleButtonMargin;

    case PM_SplitterWidth:
        return Metrics::Splitter_SplitterWidth;
    case PM_DockWidgetSeparatorExtent:
        return Metrics::Splitter_SplitterWidth;

    // fallback
    default:
        return ParentStyleClass::pixelMetric(metric, option, widget);
    }
}

//______________________________________________________________
int Style::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const
{
    switch (hint) {
    case SH_RubberBand_Mask: {
        if (auto mask = qstyleoption_cast<QStyleHintReturnMask *>(returnData)) {
            mask->region = option->rect;
            return true;

            /*
             * need to check on widget before removing inner region
             * in order to still preserve rubberband in MainWindow and QGraphicsView
             * in QMainWindow because it looks better
             * in QGraphicsView because the painting fails completely otherwise
             */

        }
        return false;
    }

    case SH_Table_GridLineColor: {
        // Visible where a table asks for its grid, as faint as the view's other edges.
        const auto &palette(option ? option->palette : widget ? widget->palette() : QApplication::palette());
        return static_cast<int>(KColorUtils::mix(palette.color(QPalette::Base), palette.color(QPalette::Text), AdwaitaMetrics::BorderAlpha).rgba());
    }
    case SH_ComboBox_ListMouseTracking:
        return true;
    // libadwaita leaves a choice to clicks and keys; the wheel scrolls the page.
    case SH_ComboBox_AllowWheelScrolling:
        return false;
#if QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)
    case SH_TabBar_AllowWheelScrolling:
        return false;
#endif
    case SH_MenuBar_MouseTracking:
        return true;
    case SH_Menu_Scrollable:
        return true;
    case SH_Menu_MouseTracking:
        return true;
    case SH_Menu_SubMenuPopupDelay:
        return 150;
    case SH_Menu_SloppySubMenus:
        return true;
    case SH_ToolButton_PopupDelay:
        return AdwaitaMetrics::ToolButtonPopupDelay;
    case SH_ToolTip_WakeUpDelay:
        return AdwaitaMetrics::ToolTipWakeUpDelay;
    case SH_ToolTip_FallAsleepDelay:
        return AdwaitaMetrics::ToolTipFallAsleepDelay;
    case SH_SpinControls_DisableOnBounds:
        return true;

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    case SH_Widget_Animate:
        return StyleConfigData::animationsEnabled();
#endif
    case SH_Menu_SupportsSections:
        return true;
    case SH_Widget_Animation_Duration:
        return StyleConfigData::animationsEnabled() ? StyleConfigData::animationsDuration() : 0;

    case SH_DialogButtonBox_ButtonsHaveIcons:
        return showIconsOnPushButtons();
    case SH_UnderlineShortcut:
        return _mnemonics->enabled();

    case SH_GroupBox_TextLabelVerticalAlignment:
        return Qt::AlignVCenter;
    case SH_TabBar_Alignment: {
        // Tabs over a framed page center on it; document tabs line up from the start.
        const auto frameOption(qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option));
        const bool framed(frameOption && frameOption->lineWidth != 0);
        return StyleConfigData::tabBarDrawCenteredTabs() || framed ? Qt::AlignCenter : Qt::AlignLeft;
    }
    case SH_ToolBox_SelectedPageTitleBold:
        return false;
    case SH_ScrollBar_MiddleClickAbsolutePosition:
        return true;
    case SH_ScrollView_FrameOnlyAroundContents:
        return false;
    case SH_FormLayoutFormAlignment:
        return Qt::AlignLeft | Qt::AlignTop;
    case SH_FormLayoutLabelAlignment:
        return Qt::AlignRight;
    case SH_FormLayoutFieldGrowthPolicy:
        return QFormLayout::AllNonFixedFieldsGrow;
    case SH_FormLayoutWrapPolicy:
        return QFormLayout::DontWrapRows;
    case SH_MessageBox_TextInteractionFlags:
        return Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse;
    case SH_ProgressDialog_CenterCancelButton:
        return false;
    case SH_MessageBox_CenterButtons:
        return false;

    case SH_FocusFrame_AboveWidget:
        return true;
    case SH_FocusFrame_Mask:
        return false;

    case SH_RequestSoftwareInputPanel:
        return RSIP_OnMouseClick;
    case SH_TitleBar_NoBorder:
        return true;
    case SH_DockWidget_ButtonsHaveFrame:
        return false;
    default:
        return ParentStyleClass::styleHint(hint, option, widget, returnData);
    }
}

//______________________________________________________________
QRect Style::subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget) const
{
    switch (element) {
    case SE_PushButtonContents:
        return pushButtonContentsRect(option, widget);
    case SE_CheckBoxContents:
        return checkBoxContentsRect(option, widget);
    case SE_RadioButtonContents:
        return checkBoxContentsRect(option, widget);
    case SE_LineEditContents:
        return lineEditContentsRect(option, widget);
    case SE_ProgressBarGroove:
        return progressBarGrooveRect(option, widget);
    case SE_ProgressBarContents:
        return progressBarContentsRect(option, widget);
    case SE_ProgressBarLabel:
        return progressBarLabelRect(option, widget);
    case SE_FrameContents:
        return frameContentsRect(option, widget);
    case SE_ShapedFrameContents:
        if (const auto card = BigPrivate::layoutCard(widget)) {
            return option->rect.marginsRemoved(card->margins);
        }
        // libadwaita's sidebar rows sit in from the pane's edges; the pane's
        // fill, painted on the frame, shows in the gutter.
        if (qobject_cast<const QAbstractScrollArea *>(widget) && widget->property(PropertyNames::sidePanelView).toBool() && widget->styleSheet().isEmpty()) {
            const int gutter = AdwaitaMetrics::NavigationSidebarGutter;
            return option->rect.adjusted(gutter, 0, -gutter, 0);
        }
        return ParentStyleClass::subElementRect(element, option, widget);
    case SE_HeaderArrow:
        return headerArrowRect(option, widget);
    case SE_HeaderLabel:
        return headerLabelRect(option, widget);
    case SE_TabBarTabLeftButton:
        return tabBarTabLeftButtonRect(option, widget);
    case SE_TabBarTabRightButton:
        return tabBarTabRightButtonRect(option, widget);
    case SE_TabWidgetTabBar:
        return tabWidgetTabBarRect(option, widget);
    case SE_TabWidgetTabContents:
        return tabWidgetTabContentsRect(option, widget);
    case SE_TabWidgetTabPane:
        return tabWidgetTabPaneRect(option, widget);
    case SE_TabWidgetLeftCorner:
        return tabWidgetCornerRect(SE_TabWidgetLeftCorner, option, widget);
    case SE_TabWidgetRightCorner:
        return tabWidgetCornerRect(SE_TabWidgetRightCorner, option, widget);
    case SE_ToolBoxTabContents:
        return toolBoxTabContentsRect(option);
    case SE_ItemViewItemCheckIndicator:
    case SE_ItemViewItemDecoration: {
        QRect baseRect = ParentStyleClass::subElementRect(element, option, widget);
        const auto viewOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        const QMargins margins = _renderer->itemViewItemMargins(viewOption);

        // This counteracts a quirk of QCommonStyle: when the view has a frame, it adds an hardcoded one pixel to the subelementrect x
        int marginAdjust = 0;
        const auto frame = viewOption ? qobject_cast<const QFrame *>(viewOption->widget) : nullptr;
        if (frame && frame->frameShape() == QFrame::StyledPanel) {
            marginAdjust = 1;
        }

        if (viewOption && (viewOption->decorationPosition == QStyleOptionViewItem::Left || viewOption->decorationPosition == QStyleOptionViewItem::Right)) {
            if ((option->direction == Qt::RightToLeft) != (viewOption->decorationPosition == QStyleOptionViewItem::Right)) {
                // Move from right to left either right aligned icons on ltr layouts or left aligned on rtl layouts
                const auto adjustment = baseRect.right() - margins.right() - Metrics::ItemView_ItemPaddingWidth + marginAdjust;
                if (viewOption->rect.width() > adjustment) {
                    baseRect.moveRight(adjustment);
                }

            } else {
                // Move from left to right either left aligned icons on ltr layouts or right aligned icons on rtl layouts
                const auto adjustment = baseRect.left() + margins.left() + Metrics::ItemView_ItemPaddingWidth - marginAdjust;
                if (viewOption->rect.width() > adjustment) {
                    baseRect.moveLeft(adjustment);
                }
            }
        }

        // This will move it down by the difference of margins.top - margin.bottom
        // Only the first item has a bigger top margin so will be moved down accordingly
        baseRect.moveTop(baseRect.top() + margins.top() - margins.bottom());

        return baseRect;
    }
    case SE_ItemViewItemText: {
        auto viewItem = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        QRect rect = ParentStyleClass::subElementRect(element, option, widget);
        if (viewItem) {
            const QMargins margins = _renderer->itemViewItemMargins(viewItem);
            const int leftInset = margins.left() + Metrics::ItemView_ItemPaddingWidth;
            const int rightInset = margins.right() + Metrics::ItemView_ItemPaddingWidth;

            // Use the font metrics to inset only as far as the text can spare,
            // so the inset itself cannot cause elision.
            const int textMargin = proxy()->pixelMetric(PM_FocusFrameHMargin, option, widget) + 1;
            const int available = rect.width() - 2 * textMargin; // viewItemDrawText() removes textMargin again
            // QTextLayout breaks the line at the text's fractional width, which
            // the integer advance can undercut by a pixel.
            const int required = int(std::ceil(QFontMetricsF(viewItem->font).horizontalAdvance(viewItem->text)));
            const int inset = qBound(0, available - required, leftInset + rightInset);

            // Shrink both sides in proportion so the text stays where it was.
            const int total = leftInset + rightInset;
            const int right = total > 0 ? inset * rightInset / total : 0;
            rect.setRight(rect.right() - right);
            rect.setLeft(rect.left() + (inset - right));
            rect.moveTop(rect.top() + margins.top() - margins.bottom());
        }

        return rect;
    }

    // fallback
    default:
        return ParentStyleClass::subElementRect(element, option, widget);
    }
}

//______________________________________________________________
QRect Style::subControlRect(ComplexControl element, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    switch (element) {
    case CC_GroupBox:
        return groupBoxSubControlRect(option, subControl, widget);
    case CC_ToolButton:
        return toolButtonSubControlRect(option, subControl, widget);
    case CC_ComboBox:
        return comboBoxSubControlRect(option, subControl, widget);
    case CC_SpinBox:
        return spinBoxSubControlRect(option, subControl, widget);
    case CC_ScrollBar:
        return scrollBarSubControlRect(option, subControl, widget);
    case CC_Dial:
        return dialSubControlRect(option, subControl, widget);
    case CC_Slider:
        return sliderSubControlRect(option, subControl, widget);

    // fallback
    default:
        return ParentStyleClass::subControlRect(element, option, subControl, widget);
    }
}

//______________________________________________________________
QSize Style::sizeFromContents(ContentsType element, const QStyleOption *option, const QSize &size, const QWidget *widget) const
{
    switch (element) {
    case CT_CheckBox:
        return checkBoxSizeFromContents(option, size, widget);
    case CT_RadioButton:
        return checkBoxSizeFromContents(option, size, widget);
    case CT_LineEdit:
        return lineEditSizeFromContents(option, size, widget);
    case CT_ComboBox:
        return comboBoxSizeFromContents(option, size, widget);
    case CT_SpinBox:
        return spinBoxSizeFromContents(option, size, widget);
    case CT_Slider:
        return sliderSizeFromContents(option, size, widget);
    case CT_PushButton:
        return pushButtonSizeFromContents(option, size, widget);
    case CT_ToolButton:
        return toolButtonSizeFromContents(option, size, widget);
    case CT_MenuBar:
        return defaultSizeFromContents(option, size, widget);
    case CT_MenuBarItem:
        return menuBarItemSizeFromContents(option, size, widget);
    case CT_MenuItem:
        return menuItemSizeFromContents(option, size, widget);
    case CT_ProgressBar:
        return progressBarSizeFromContents(option, size, widget);
    case CT_TabWidget:
        return tabWidgetSizeFromContents(option, size, widget);
    case CT_TabBarTab:
        return tabBarTabSizeFromContents(option, size, widget);
    case CT_HeaderSection:
        return headerSectionSizeFromContents(option, size, widget);
    case CT_ItemViewItem:
        return itemViewItemSizeFromContents(option, size, widget);

    // fallback
    default:
        return ParentStyleClass::sizeFromContents(element, option, size, widget);
    }
}

//______________________________________________________________
QStyle::SubControl Style::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option, const QPoint &point, const QWidget *widget) const
{
    switch (control) {
    case CC_ScrollBar: {
        auto grooveRect = subControlRect(CC_ScrollBar, option, SC_ScrollBarGroove, widget);
        if (grooveRect.contains(point)) {
            // Must be either page up/page down, or just click on the slider.
            auto sliderRect = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);

            if (sliderRect.contains(point)) {
                return SC_ScrollBarSlider;
            } else if (precedes(point, sliderRect, option)) {
                return SC_ScrollBarSubPage;
            } else {
                return SC_ScrollBarAddPage;
            }
        }

        return SC_None;
    }

    // fallback
    default:
        return ParentStyleClass::hitTestComplexControl(control, option, point, widget);
    }
}

//______________________________________________________________
void Style::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    StylePrimitive fcn;
    switch (element) {
    case PE_PanelButtonCommand:
        fcn = &Style::drawPanelButtonCommandPrimitive;
        break;
    case PE_PanelButtonTool:
        fcn = &Style::drawPanelButtonToolPrimitive;
        break;
    case PE_PanelScrollAreaCorner:
        fcn = &Style::drawPanelScrollAreaCornerPrimitive;
        break;
    case PE_PanelMenu:
        fcn = &Style::drawPanelMenuPrimitive;
        break;
    case PE_PanelTipLabel:
        fcn = &Style::drawPanelTipLabelPrimitive;
        break;
    case PE_PanelItemViewItem:
        fcn = &Style::drawPanelItemViewItemPrimitive;
        break;
    case PE_PanelLineEdit: {
        const auto frameOption = qstyleoption_cast<const QStyleOptionFrame *>(option);
        const bool isQuickControl = isQtQuickControl(option);
        // A frameless editor inside a composite control, such as KUrlNavigator's,
        // must not paint a second background or focus ring over the control's.
        if (!isQuickControl && widget && frameOption && frameOption->lineWidth == 0) {
            return;
        }
        fcn = &Style::drawFrameLineEditPrimitive;
    } break;
    case PE_IndicatorCheckBox:
        fcn = &Style::drawIndicatorCheckBoxPrimitive;
        break;
    case PE_IndicatorRadioButton:
        fcn = &Style::drawIndicatorRadioButtonPrimitive;
        break;
    case PE_IndicatorButtonDropDown:
        fcn = &Style::drawIndicatorButtonDropDownPrimitive;
        break;
    case PE_IndicatorTabClose:
        fcn = &Style::drawIndicatorTabClosePrimitive;
        break;
    case PE_IndicatorTabTear:
        fcn = &Style::drawIndicatorTabTearPrimitive;
        break;
    case PE_IndicatorArrowUp:
        fcn = &Style::drawIndicatorArrowUpPrimitive;
        break;
    case PE_IndicatorArrowDown:
        fcn = &Style::drawIndicatorArrowDownPrimitive;
        break;
    case PE_IndicatorArrowLeft:
        fcn = &Style::drawIndicatorArrowLeftPrimitive;
        break;
    case PE_IndicatorArrowRight:
        fcn = &Style::drawIndicatorArrowRightPrimitive;
        break;
    case PE_IndicatorHeaderArrow:
        fcn = &Style::drawIndicatorHeaderArrowPrimitive;
        break;
    case PE_IndicatorToolBarHandle:
        fcn = &Style::drawIndicatorToolBarHandlePrimitive;
        break;
    case PE_IndicatorToolBarSeparator:
        fcn = &Style::drawIndicatorToolBarSeparatorPrimitive;
        break;
    case PE_IndicatorBranch:
        fcn = &Style::drawIndicatorBranchPrimitive;
        break;
    case PE_FrameStatusBarItem:
        fcn = &Style::emptyPrimitive;
        break;
    case PE_Frame:
        fcn = &Style::drawFramePrimitive;
        break;
    case PE_FrameLineEdit:
        fcn = &Style::drawFrameLineEditPrimitive;
        break;
    case PE_FrameMenu:
        fcn = &Style::drawFrameMenuPrimitive;
        break;
    case PE_FrameGroupBox:
        fcn = &Style::drawFrameGroupBoxPrimitive;
        break;
    case PE_FrameTabWidget:
        fcn = &Style::drawFrameTabWidgetPrimitive;
        break;
    case PE_FrameTabBarBase:
        fcn = &Style::emptyPrimitive;
        break;
    case PE_FrameWindow:
        fcn = &Style::drawFrameWindowPrimitive;
        break;
    case PE_FrameFocusRect:
        fcn = _frameFocusPrimitive;
        break;
    case PE_IndicatorDockWidgetResizeHandle:
        fcn = &Style::emptyPrimitive;
        break;
    case PE_PanelStatusBar:
        fcn = &Style::emptyPrimitive;
        break;
    case PE_Widget:
        fcn = &Style::drawWidgetPrimitive;
        break;

    // fallback
    default:
        break;
    }

    painter->save();

    // call function if implemented
    if (!(fcn && fcn(*this, option, painter, widget))) {
        ParentStyleClass::drawPrimitive(element, option, painter, widget);
    }

    painter->restore();
}

bool Style::drawWidgetPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // Main windows and dialogs paint their tools area in eventFilter(), early enough for a translucent header.

    if (widget && widget->inherits("KMultiTabBar")) {
        enum class Position {
            Left,
            Right,
            Top,
            Bottom,
        };

        const Position position = static_cast<Position>(widget->property("position").toInt());
        const auto splitterWidth = Metrics::Splitter_SplitterWidth;
        QRect rect = option->rect;

        if (position == Position::Top || position == Position::Bottom) {
            return true;
        }

        if ((position == Position::Left && widget->layoutDirection() == Qt::LeftToRight)
            || (position == Position::Right && widget->layoutDirection() == Qt::RightToLeft)) {
            rect.setX(rect.width() - splitterWidth);
        }

        rect.setWidth(splitterWidth);

        const auto color = KColorUtils::mix(option->palette.color(QPalette::Window), option->palette.color(QPalette::WindowText), AdwaitaMetrics::BorderAlpha);
        _renderer->renderSeparator(painter, rect, color, true);
    }
    return true;
}

//______________________________________________________________
void Style::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    if (element == CE_ItemViewItem && BigPrivate::isCompletionBoxWidget(widget)) {
        const auto viewOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (viewOption) {
            QStyleOptionViewItem backgroundOption(*viewOption);
            backgroundOption.rect.adjust(AdwaitaMetrics::MenuMargin, 0, -AdwaitaMetrics::MenuMargin, 0);
            for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
                backgroundOption.palette.setColor(group, AccentRole, backgroundOption.palette.color(group, QPalette::Text));
                backgroundOption.palette.setColor(group, QPalette::HighlightedText, backgroundOption.palette.color(group, QPalette::Text));
            }
            drawPanelItemViewItemPrimitive(&backgroundOption, painter, widget);

            QStyleOptionViewItem contentOption(backgroundOption);
            contentOption.rect.adjust(AdwaitaMetrics::MenuPadding, 0, -AdwaitaMetrics::MenuPadding, 0);
            contentOption.state &= ~(State_Selected | State_MouseOver);
            ParentStyleClass::drawControl(element, &contentOption, painter, widget);
            return;
        }
    }

    if (element == CE_HeaderLabel) {
        const auto headerOption = qstyleoption_cast<const QStyleOptionHeader *>(option);
        if (headerOption) {
            BigPrivate::PainterStateSaver stateSaver(painter);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            // The second version carries the elide mode QHeaderView asks for.
            QStyleOptionHeaderV2 adjustedOption;
            if (const auto headerV2 = qstyleoption_cast<const QStyleOptionHeaderV2 *>(option)) {
                adjustedOption = *headerV2;
            } else {
                static_cast<QStyleOptionHeader &>(adjustedOption) = *headerOption;
            }
            const bool unelided = adjustedOption.textElideMode == Qt::ElideNone;
#else
            // Qt 5's QHeaderView elides the text itself, before the style sees it.
            QStyleOptionHeader adjustedOption(*headerOption);
            const bool unelided = true;
#endif
            const bool enabled = option->state.testFlag(State_Enabled);
            const bool active = enabled && option->state.testFlag(State_Sunken);
            const bool hovered = enabled && option->state.testFlag(State_MouseOver);
            // Dimmed until hovered or pressed, but text: 4.5:1 on the header's view
            // surface and on the window, whichever reads worse.
            const QColor text = option->palette.color(QPalette::WindowText);
            QColor headerText = text;
            if (!active) {
                headerText = BigPrivate::readableDimmedText(text, option->palette.color(QPalette::Window));
                const QColor onView = BigPrivate::readableDimmedText(text, option->palette.color(QPalette::Base));
                if (BigPrivate::contrastRatio(onView, option->palette.color(QPalette::Base))
                    > BigPrivate::contrastRatio(headerText, option->palette.color(QPalette::Base))) {
                    headerText = onView;
                }
            }
            if (hovered && !active) {
                headerText = KColorUtils::mix(headerText, text, 0.5);
            }
            if (!enabled) {
                headerText = _renderer->alphaColor(headerText, AdwaitaMetrics::DisabledOpacity);
            }
            for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
                adjustedOption.palette.setColor(group, QPalette::ButtonText, headerText);
                adjustedOption.palette.setColor(group, QPalette::WindowText, headerText);
            }
            // A label wider than its room, which an application left unelided, starts
            // at its leading edge and takes the section's padding there, as Kvantum
            // drew it, instead of losing letters on both sides of its center. Qt
            // draws a sorted or current column's label bold.
            QFont labelFont(painter->font());
            labelFont.setBold(labelFont.bold() || option->state.testFlag(State_On));
            const QFontMetrics labelMetrics(labelFont);
            int labelWidth = 0;
            for (const auto &line : QStringView(adjustedOption.text).split(QLatin1Char('\n'))) {
                labelWidth = qMax(labelWidth, labelMetrics.horizontalAdvance(line.toString()));
            }
            const int room =
                adjustedOption.rect.width() - (adjustedOption.icon.isNull() ? 0 : Metrics::Header_ItemSpacing + pixelMetric(PM_SmallIconSize, option, widget));
            if (unelided && labelWidth > 0 && labelWidth > room) {
                const Qt::Alignment leadingEdge = option->direction == Qt::RightToLeft ? Qt::AlignRight : Qt::AlignLeft;
                adjustedOption.textAlignment = (adjustedOption.textAlignment & ~Qt::AlignHorizontal_Mask) | leadingEdge | Qt::AlignAbsolute;
                adjustedOption.rect = visualRect(option, visualRect(option, adjustedOption.rect).adjusted(-Metrics::Header_MarginWidth, 0, 0, 0));
            }
            ParentStyleClass::drawControl(element, &adjustedOption, painter, widget);
            return;
        }
    }

    if (element == CE_ItemViewItem && option->state.testFlag(State_Selected)) {
        const auto viewOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (viewOption) {
            QStyleOptionViewItem adjustedOption(*viewOption);
            if (BigPrivate::isCalendarCell(widget)) {
                BigPrivate::PainterStateSaver stateSaver(painter);
                painter->fillRect(option->rect, option->palette.brush(QPalette::Base));
                QRectF selectionRect(option->rect);
                selectionRect.adjust(AdwaitaMetrics::CalendarDayInset,
                                     AdwaitaMetrics::CalendarDayInset,
                                     -AdwaitaMetrics::CalendarDayInset,
                                     -AdwaitaMetrics::CalendarDayInset);
                _renderer->renderFocusRect(painter, selectionRect, option->palette.color(AccentRole), QColor(), {}, AdwaitaMetrics::frameRadius());
                painter->setFont(viewOption->font);
                drawItemText(painter,
                             option->rect,
                             Qt::AlignCenter,
                             option->palette,
                             option->state.testFlag(State_Enabled),
                             viewOption->text,
                             QPalette::HighlightedText);
                return;
            }
            const auto itemView = BigPrivate::itemViewForWidget(widget);
            if (itemView && itemView->model() && itemView->model()->columnCount() > 1) {
                BigPrivate::PainterStateSaver stateSaver(painter);
                const auto hoveredIndex = itemView->viewport()->property(ItemViewHoveredIndexProperty).value<QPersistentModelIndex>();
                const bool rowHovered = hoveredIndex.isValid() && hoveredIndex.model() == viewOption->index.model()
                    && hoveredIndex.parent() == viewOption->index.parent() && hoveredIndex.row() == viewOption->index.row();
                const auto backgroundRole = viewOption->features.testFlag(QStyleOptionViewItem::Alternate) ? QPalette::AlternateBase : QPalette::Base;
                painter->fillRect(option->rect,
                                  viewOption->backgroundBrush.style() == Qt::NoBrush ? option->palette.brush(backgroundRole) : viewOption->backgroundBrush);
                auto selection = option->palette.color(AccentRole);
                const qreal selectionOpacity = rowHovered && QApplication::mouseButtons().testFlag(Qt::LeftButton)
                    ? AdwaitaMetrics::ViewSelectedPressedOverlayAlpha
                    : rowHovered ? AdwaitaMetrics::ViewSelectedHoverOverlayAlpha
                                 : AdwaitaMetrics::ViewSelectedOverlayAlpha;
                selection.setAlphaF(selection.alphaF() * selectionOpacity);
                painter->fillRect(option->rect, selection);
                adjustedOption.state &= ~(State_Selected | State_MouseOver | State_Sunken | State_HasFocus);
                adjustedOption.backgroundBrush = Qt::NoBrush;
                ParentStyleClass::drawControl(element, &adjustedOption, painter, widget);
                return;
            }
            for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
                adjustedOption.palette.setColor(group, QPalette::HighlightedText, adjustedOption.palette.color(group, QPalette::Text));
            }
            if (StyleConfigData::sidebarCurrentTint() > 0 && BigPrivate::isNavigationSidebarItem(widget, viewOption)) {
                adjustedOption.font = withWeight(adjustedOption.font, QFont::Bold);
            }
            ParentStyleClass::drawControl(element, &adjustedOption, painter, widget);
            return;
        }
    }

    if (element == CE_ItemViewItem && BigPrivate::isCalendarCell(widget)) {
        const auto viewOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        const auto calendar = BigPrivate::calendarForWidget(widget);
        if (BigPrivate::isCalendarCurrentDate(calendar, viewOption)) {
            BigPrivate::PainterStateSaver stateSaver(painter);
            ParentStyleClass::drawControl(element, option, painter, widget);
            const auto marker = KColorUtils::mix(option->palette.color(QPalette::Base), option->palette.color(QPalette::Text), AdwaitaMetrics::BorderAlpha);
            QRect markerRect = option->rect.adjusted(AdwaitaMetrics::CalendarDayInset, 0, -AdwaitaMetrics::CalendarDayInset, -AdwaitaMetrics::CalendarDayInset);
            markerRect.setTop(markerRect.bottom() - AdwaitaMetrics::CalendarTodayMarkerHeight + 1);
            painter->fillRect(markerRect, marker);
            return;
        }
        const auto otherMonthTextColor = BigPrivate::calendarOtherMonthTextColor(calendar, viewOption);
        const bool usesDefaultWeekendForeground = BigPrivate::usesDefaultCalendarWeekendForeground(calendar, viewOption);
        if (otherMonthTextColor.isValid() || usesDefaultWeekendForeground) {
            BigPrivate::PainterStateSaver stateSaver(painter);
            QStyleOptionViewItem adjustedOption(*viewOption);
            for (const QPalette::ColorGroup colorGroup : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
                const auto text = otherMonthTextColor.isValid() ? QBrush(KColorUtils::mix(calendar->palette().color(colorGroup, QPalette::Base),
                                                                                          otherMonthTextColor,
                                                                                          AdwaitaMetrics::CalendarOtherMonthTextAlpha))
                                                                : calendar->palette().brush(colorGroup, QPalette::Text);
                adjustedOption.palette.setBrush(colorGroup, QPalette::Text, text);
                adjustedOption.palette.setBrush(colorGroup, QPalette::WindowText, text);
            }
            ParentStyleClass::drawControl(element, &adjustedOption, painter, widget);
            return;
        }
    }

    StyleControl fcn;

#if BREEZE_HAVE_KSTYLE
    if (element == CE_CapacityBar) {
        fcn = &Style::drawProgressBarControl;
    } else if (element == CE_IconButton) {
        fcn = &Style::drawIconButtonControl;

    } else
#endif
    {
        switch (element) {
        case CE_PushButtonBevel:
            fcn = &Style::drawPanelButtonCommandPrimitive;
            break;
        case CE_PushButtonLabel:
            fcn = &Style::drawPushButtonLabelControl;
            break;
        case CE_CheckBoxLabel:
            fcn = &Style::drawCheckBoxLabelControl;
            break;
        case CE_RadioButtonLabel:
            fcn = &Style::drawCheckBoxLabelControl;
            break;
        case CE_ToolButtonLabel:
            fcn = &Style::drawToolButtonLabelControl;
            break;
        case CE_ComboBoxLabel:
            fcn = &Style::drawComboBoxLabelControl;
            break;
        case CE_MenuBarEmptyArea:
            fcn = &Style::emptyControl;
            break;
        case CE_MenuBarItem:
            fcn = &Style::drawMenuBarItemControl;
            break;
        case CE_MenuItem:
            fcn = &Style::drawMenuItemControl;
            break;
        case CE_ToolBar:
            fcn = &Style::emptyControl;
            break;
        case CE_ProgressBar:
            fcn = &Style::drawProgressBarControl;
            break;
        case CE_ProgressBarContents:
            fcn = &Style::drawProgressBarContentsControl;
            break;
        case CE_ProgressBarGroove:
            fcn = &Style::drawProgressBarGrooveControl;
            break;
        case CE_ProgressBarLabel:
            fcn = &Style::drawProgressBarLabelControl;
            break;
        case CE_ScrollBarSlider:
            fcn = &Style::drawScrollBarSliderControl;
            break;
        case CE_ScrollBarAddLine:
            fcn = &Style::emptyControl;
            break;
        case CE_ScrollBarSubLine:
            fcn = &Style::emptyControl;
            break;
        case CE_ScrollBarAddPage:
            fcn = &Style::emptyControl;
            break;
        case CE_ScrollBarSubPage:
            fcn = &Style::emptyControl;
            break;
        case CE_ShapedFrame:
            fcn = &Style::drawShapedFrameControl;
            break;
        case CE_FocusFrame:
            fcn = &Style::drawFocusFrame;
            break;
        case CE_RubberBand:
            fcn = &Style::drawRubberBandControl;
            break;
        case CE_SizeGrip:
            fcn = &Style::emptyControl;
            break;
        case CE_HeaderSection:
            fcn = &Style::drawHeaderSectionControl;
            break;
        case CE_HeaderEmptyArea:
            fcn = &Style::drawHeaderEmptyAreaControl;
            break;
        case CE_TabBarTabLabel:
            fcn = &Style::drawTabBarTabLabelControl;
            break;
        case CE_TabBarTabShape:
            fcn = &Style::drawTabBarTabShapeControl;
            break;
        case CE_ToolBoxTabLabel:
            fcn = &Style::drawToolBoxTabLabelControl;
            break;
        case CE_ToolBoxTabShape:
            fcn = &Style::drawToolBoxTabShapeControl;
            break;
        case CE_DockWidgetTitle:
            fcn = &Style::drawDockWidgetTitleControl;
            break;
        case QStyle::CE_Splitter:
            fcn = &Style::drawSplitterControl;
            break;

        // fallback
        default:
            break;
        }
    }

    painter->save();

    // call function if implemented
    if (!(fcn && fcn(*this, option, painter, widget))) {
        ParentStyleClass::drawControl(element, option, painter, widget);
    }

    painter->restore();
}

//______________________________________________________________
void Style::drawComplexControl(ComplexControl element, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    StyleComplexControl fcn;
    switch (element) {
    case CC_GroupBox:
        fcn = &Style::drawGroupBoxComplexControl;
        break;
    case CC_ToolButton:
        fcn = &Style::drawToolButtonComplexControl;
        break;
    case CC_ComboBox:
        fcn = &Style::drawComboBoxComplexControl;
        break;
    case CC_SpinBox:
        fcn = &Style::drawSpinBoxComplexControl;
        break;
    case CC_Slider:
        fcn = &Style::drawSliderComplexControl;
        break;
    case CC_Dial:
        fcn = &Style::drawDialComplexControl;
        break;
    case CC_ScrollBar:
        fcn = &Style::drawScrollBarComplexControl;
        break;
    case CC_TitleBar:
        fcn = &Style::drawTitleBarComplexControl;
        break;

    // fallback
    default:
        break;
    }

    painter->save();

    // call function if implemented
    if (!(fcn && fcn(*this, option, painter, widget))) {
        ParentStyleClass::drawComplexControl(element, option, painter, widget);
    }

    painter->restore();
}

//___________________________________________________________________________________
void Style::drawItemText(QPainter *painter,
                         const QRect &rect,
                         int flags,
                         const QPalette &palette,
                         bool enabled,
                         const QString &text,
                         QPalette::ColorRole textRole) const
{
    // hide mnemonics if requested
    if (!_mnemonics->enabled() && (flags & Qt::TextShowMnemonic) && !(flags & Qt::TextHideMnemonic)) {
        flags &= ~Qt::TextShowMnemonic;
        flags |= Qt::TextHideMnemonic;
    }

    // make sure vertical alignment is defined
    // fallback on Align::VCenter if not
    if (!(flags & Qt::AlignVertical_Mask)) {
        flags |= Qt::AlignVCenter;
    }

    return ParentStyleClass::drawItemText(painter, rect, flags, palette, enabled, text, textRole);
}

bool Style::event(QEvent *e)
{
    // Adapted from QMacStyle::event()
    if (e->type() == QEvent::FocusIn) {
        QWidget *target = nullptr;
        auto focusWidget = QApplication::focusWidget();
        if (auto graphicsView = qobject_cast<QGraphicsView *>(focusWidget)) {
            QGraphicsItem *focusItem = graphicsView->scene() ? graphicsView->scene()->focusItem() : nullptr;
            if (focusItem && focusItem->type() == QGraphicsProxyWidget::Type) {
                auto proxy = static_cast<QGraphicsProxyWidget *>(focusItem);
                if (proxy->widget()) {
                    focusWidget = proxy->widget()->focusWidget();
                }
            }
        }

        if (focusWidget) {
            auto focusEvent = static_cast<QFocusEvent *>(e);
            auto focusReason = focusEvent->reason();
            bool hasKeyboardFocusReason = focusReason == Qt::TabFocusReason || focusReason == Qt::BacktabFocusReason || focusReason == Qt::ShortcutFocusReason;
            if (hasKeyboardFocusReason) {
                auto focusProxy = focusWidget->focusProxy();
                while (focusProxy != nullptr) {
                    focusWidget = focusProxy;
                    focusProxy = focusWidget->focusProxy();
                }
                // Every other control draws its own ring; a second one from the frame would double it.
                const auto textEdit = qobject_cast<QTextEdit *>(focusWidget);
                const bool textEditOwnsRing = textEdit && textEdit->frameShape() == QFrame::StyledPanel && textEdit->frameShadow() != QFrame::Plain;
                const auto groupBox = qobject_cast<QGroupBox *>(focusWidget);
                if ((textEdit && !textEditOwnsRing) || (groupBox && !groupBox->isCheckable())) {
                    target = focusWidget;
                }
            }
        }

        if (_focusFrame) {
            // sets to nullptr or a widget
            _focusFrame->setWidget(target);
        } else if (target) { // only create if there is a widget
            _focusFrame = new QFocusFrame(target);
            _focusFrame->setWidget(target);
        }
    } else if (e->type() == QEvent::FocusOut) {
        if (_focusFrame) {
            _focusFrame->setWidget(nullptr);
        }
    }
    return ParentStyleClass::event(e);
}

//_____________________________________________________________________
bool Style::eventFilter(QObject *object, QEvent *event)
{
    // Events still arrive during static destruction, when StyleConfigData may
    // already be gone; nothing here matters once the application closes.
    if (!qApp || QCoreApplication::closingDown()) {
        return false;
    }

    // Every event of every object passes here; only these are handled.
    switch (event->type()) {
    case QEvent::Paint:
    case QEvent::Show:
    case QEvent::Hide:
    case QEvent::WindowActivate:
    case QEvent::WindowDeactivate:
    case QEvent::FocusIn:
    case QEvent::FocusOut:
    case QEvent::Enter:
    case QEvent::Leave:
    case QEvent::HoverEnter:
    case QEvent::HoverLeave:
    case QEvent::HoverMove:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseMove:
    case QEvent::EnabledChange:
    case QEvent::PaletteChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::DynamicPropertyChange:
        break;
    case QEvent::MouseButtonPress:
        _keyboardNavigation = false;
        break;
    case QEvent::KeyPress:
        // A modifier alone, as Ctrl for a zoom by wheel, moves nothing.
        switch (static_cast<QKeyEvent *>(event)->key()) {
        case Qt::Key_Shift:
        case Qt::Key_Control:
        case Qt::Key_Meta:
        case Qt::Key_Alt:
        case Qt::Key_AltGr:
        case Qt::Key_Super_L:
        case Qt::Key_Super_R:
        case Qt::Key_Hyper_L:
        case Qt::Key_Hyper_R:
        case Qt::Key_CapsLock:
        case Qt::Key_NumLock:
            break;
        default:
            _keyboardNavigation = true;
        }
        return ParentStyleClass::eventFilter(object, event);
    case QEvent::Resize:
        if (auto frame = qobject_cast<QFrame *>(object)) {
            updateLayoutCard(frame);
        }
        return ParentStyleClass::eventFilter(object, event);
    case QEvent::Expose:
        // A window that can show the desktop through asks again, before its
        // first paint, whether the compositor blurs it.
        if (auto window = qobject_cast<QWindow *>(object);
            window && window->isExposed() && window->format().hasAlpha() && AdwaitaMetrics::refreshBlurAvailability()) {
            scheduleConfigurationReload();
        }
        return ParentStyleClass::eventFilter(object, event);
    default:
        return ParentStyleClass::eventFilter(object, event);
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // QApplication::setPalette() finishes propagating inherited palettes after
    // sending this event. Refresh our explicit Adwaita palettes on the next
    // event-loop turn so Qt cannot overwrite them with the previous palette.
    const auto paletteChangeWidget = qobject_cast<QWidget *>(object);
    if (event->type() == QEvent::ApplicationPaletteChange && (object == qApp || (paletteChangeWidget && paletteChangeWidget->isWindow()))) {
        scheduleConfigurationReload();
    }
#endif

    // Adwaita draws a focus ring only for keyboard focus, as GTK does.
    if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
        const char *property = nullptr;
        if (qobject_cast<QAbstractButton *>(object)) {
            property = ButtonVisualFocusProperty;
        } else if (auto comboBox = qobject_cast<QComboBox *>(object); comboBox && !comboBox->isEditable()) {
            property = ButtonVisualFocusProperty;
        } else if (qobject_cast<QTabBar *>(object)) {
            property = TabVisualFocusProperty;
        } else if (qobject_cast<QSlider *>(object)) {
            property = SliderVisualFocusProperty;
        } else if (qobject_cast<QDial *>(object)) {
            property = DialVisualFocusProperty;
        } else if (auto groupBox = qobject_cast<QGroupBox *>(object); groupBox && groupBox->isCheckable()) {
            property = GroupBoxVisualFocusProperty;
        }
        // Focus that leaves and returns with the window, a popup or the menu bar keeps how it was given.
        const auto reason = static_cast<QFocusEvent *>(event)->reason();
        const bool returnsFocus = reason == Qt::ActiveWindowFocusReason || reason == Qt::PopupFocusReason || reason == Qt::MenuBarFocusReason;
        if (property && !returnsFocus) {
            bool visualFocus = false;
            if (event->type() == QEvent::FocusIn) {
                visualFocus = reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason || reason == Qt::ShortcutFocusReason;
            }
            auto widget = static_cast<QWidget *>(object);
            widget->setProperty(property, visualFocus);
            widget->update();
        }
    }

    // A view or Dolphin's status bar is polished while its window is laid out,
    // before the window takes its alpha channel: each settles once shown.
    if (event->type() == QEvent::Show && object->isWidgetType()) {
        auto widget = static_cast<QWidget *>(object);
        if (widget->property(TranslucentPlaneProperty).toBool()) {
            updateTranslucentPlanes(widget);
        }
        if (BigPrivate::takesTitleBarTone(widget)) {
            updateTitleBarTonePalette(widget);
        }
    }

    // A bar shown or hidden in a window's layout gives or takes its tools area.
    if ((event->type() == QEvent::Show || event->type() == QEvent::Hide) && (qobject_cast<QToolBar *>(object) || qobject_cast<QMenuBar *>(object))) {
        if (auto window = static_cast<QWidget *>(object)->parentWidget(); BigPrivate::takesTitleBarTone(window)) {
            updateTitleBarTonePalette(window);
        }
    }

    // A palette that still holds the bar's tone only passed down from the
    // application's; another Window is the program's own, and the original.
    if (event->type() == QEvent::PaletteChange && !BigPrivate::stylePaletteChanges && object->property(TitleBarTonePaletteProperty).isValid()) {
        auto widget = static_cast<QWidget *>(object);
        QColor tone = _toolsArea->palette().color(QPalette::Active, QPalette::Window);
        tone.setAlpha(255);
        if (widget->palette().color(QPalette::Active, QPalette::Window) != tone) {
            widget->setProperty(TitleBarTonePaletteProperty, QVariant());
            updateTitleBarTonePalette(widget);
        }
    }

    // Dolphin turns KUrlNavigator's own background off in its toolbar; as GTK's
    // path bar, the location sits in one field, laid under the path's buttons.
    // The editor, when shown, draws its own.
    if (event->type() == QEvent::Paint && object->inherits("KUrlNavigator")) {
        auto navigator = static_cast<QWidget *>(object);
        const auto editor = navigator->findChild<QLineEdit *>();
        if (!editor || !editor->isVisibleTo(navigator)) {
            QPainter painter(navigator);
            QStyleOptionFrame option;
            option.initFrom(navigator);
            option.lineWidth = 1;
            option.state &= ~State_HasFocus;
            drawFrameLineEditPrimitive(&option, &painter, navigator);
        }
    }

    // KIO draws the path's crumbs in the active text whatever the window's
    // state; out of focus they take the inactive text the field under them
    // follows, as GTK fades its header bar's content.
    if ((event->type() == QEvent::WindowActivate || event->type() == QEvent::WindowDeactivate || event->type() == QEvent::Show)
        && object->inherits("KUrlNavigator")) {
        auto navigator = static_cast<QWidget *>(object);
        const QPalette inherited = navigator->parentWidget() ? navigator->parentWidget()->palette() : qApp->palette();
        const auto state = navigator->isActiveWindow() ? QPalette::Active : QPalette::Inactive;
        QPalette palette = navigator->palette();
        palette.setColor(QPalette::Active, QPalette::Text, inherited.color(state, QPalette::Text));
        BigPrivate::setStylePalette(navigator, palette);
    }

    if (auto mw = qobject_cast<QMainWindow *>(object)) {
        return eventFilterMainWindow(mw, event);
    } else if (auto dialog = qobject_cast<QDialog *>(object)) {
        return eventFilterDialog(dialog, event);
    } else if (auto dockWidget = qobject_cast<QDockWidget *>(object)) {
        return eventFilterDockWidget(dockWidget, event);
    } else if (auto subWindow = qobject_cast<QMdiSubWindow *>(object)) {
        return eventFilterMdiSubWindow(subWindow, event);
    } else if (auto commandLinkButton = qobject_cast<QCommandLinkButton *>(object)) {
        return eventFilterCommandLinkButton(commandLinkButton, event);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    else if (object == qApp && event->type() == QEvent::DynamicPropertyChange) {
        auto ev = static_cast<QDynamicPropertyChangeEvent *>(event);
        if (ev->propertyName() == "KDE_COLOR_SCHEME_PATH") {
            loadConfiguration();
        }
    }
#endif

    if (event->type() == QEvent::DynamicPropertyChange) {
        BigPrivate::forgetItemViewKind(object);
    }

    if (object->isWidgetType()) {
        QWidget *widget = static_cast<QWidget *>(object);

        // The application changed a palette the style derives one from: take
        // the new one as the original and derive again. Not when it sets its
        // own selection color on the palette the style derived from: Telegram's
        // message field does so on every paint, and deriving again would
        // repaint without end. A palette that sets no selection, as a reset to
        // QPalette(), is derived from like any other.
        if (event->type() == QEvent::PaletteChange && !BigPrivate::stylePaletteChanges) {
            if (const QVariant original = widget->property(TextSelectionPaletteProperty); original.isValid()
                && !(widget->palette().isBrushSet(QPalette::Active, QPalette::Highlight) && widget->palette() == original.value<QPalette>())) {
                widget->setProperty(TextSelectionPaletteProperty, QVariant());
                BigPrivate::updateTextSelectionPalette(widget, widget->hasFocus());
            }
            if (widget->property(SpinBoxEditorPaletteProperty).isValid()) {
                widget->setProperty(SpinBoxEditorPaletteProperty, QVariant());
                if (auto spinBox = qobject_cast<QAbstractSpinBox *>(widget->parentWidget())) {
                    updateSpinBoxEditorPalette(spinBox);
                }
            }
            if (widget->property(ItemListPaletteProperty).toBool()) {
                BigPrivate::updateItemListPalette(widget);
            }
            if (auto scrollArea = qobject_cast<QAbstractScrollArea *>(widget); scrollArea && scrollArea->property(SidePanelPaletteProperty).isValid()) {
                scrollArea->setProperty(SidePanelPaletteProperty, QVariant());
                polishScrollArea(scrollArea);
            }
        }

        auto entryActionEffect = qobject_cast<QGraphicsOpacityEffect *>(widget->graphicsEffect());
        if (entryActionEffect && widget->property(EntryActionEffectProperty).value<QObject *>() == entryActionEffect) {
            qreal opacity = -1;
            if (!widget->isEnabled()) {
                opacity = AdwaitaMetrics::EntryIconOpacity;
            } else {
                switch (event->type()) {
                case QEvent::Enter:
                case QEvent::HoverEnter:
                    opacity = 1.0;
                    break;
                case QEvent::Leave:
                case QEvent::HoverLeave:
                    opacity = AdwaitaMetrics::EntryIconOpacity;
                    break;
                case QEvent::MouseButtonPress:
                    opacity = AdwaitaMetrics::EntryIconPressedOpacity;
                    break;
                case QEvent::MouseButtonRelease:
                    opacity = widget->underMouse() ? 1.0 : AdwaitaMetrics::EntryIconOpacity;
                    break;
                case QEvent::EnabledChange:
                    opacity = widget->underMouse() ? 1.0 : AdwaitaMetrics::EntryIconOpacity;
                    break;
                default:
                    break;
                }
            }
            // Only a change repaints: a repaint is itself an event here.
            if (opacity >= 0 && !qFuzzyCompare(entryActionEffect->opacity(), opacity)) {
                entryActionEffect->setOpacity(opacity);
                widget->update();
            }
        }

        if (BigPrivate::usesTextSelectionPalette(widget) && (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)) {
            BigPrivate::updateTextSelectionPalette(widget, event->type() == QEvent::FocusIn);
        }

        const auto itemView = qobject_cast<QAbstractItemView *>(widget->parentWidget());
        if (itemView && itemView->viewport() == widget && itemView->model() && itemView->model()->columnCount() > 1) {
            if (event->type() == QEvent::HoverMove) {
                const auto hoverEvent = static_cast<QHoverEvent *>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const auto hoverPosition = hoverEvent->position().toPoint();
#else
                const auto hoverPosition = hoverEvent->pos();
#endif
                const QPersistentModelIndex hoveredIndex(itemView->indexAt(hoverPosition));
                const auto previousIndex = widget->property(ItemViewHoveredIndexProperty).value<QPersistentModelIndex>();
                if (previousIndex != hoveredIndex) {
                    widget->setProperty(ItemViewHoveredIndexProperty, QVariant::fromValue(hoveredIndex));
                    // Only the rows the pointer leaves and enters change, each
                    // across every column.
                    for (const QModelIndex &index : {QModelIndex(previousIndex), QModelIndex(hoveredIndex)}) {
                        if (index.isValid()) {
                            const QRect cell = itemView->visualRect(index);
                            widget->update(0, cell.top(), widget->width(), cell.height());
                        }
                    }
                }
            } else if (event->type() == QEvent::HoverLeave) {
                if (widget->property(ItemViewHoveredIndexProperty).value<QPersistentModelIndex>().isValid()) {
                    widget->setProperty(ItemViewHoveredIndexProperty, QVariant::fromValue(QPersistentModelIndex()));
                    widget->update();
                }
            } else if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease) {
                widget->update();
            }
        }

        if (widget->objectName() == QLatin1String("KPageView::Search") || widget->objectName() == QLatin1String("KPageView::TitleWidget")) {
            return eventFilterPageViewHeader(widget, event);
        } else if (qobject_cast<QAbstractScrollArea *>(widget) || widget->inherits("KTextEditor::View")) {
            return eventFilterScrollArea(widget, event);
        } else if (widget->inherits("QComboBoxPrivateContainer")) {
            return eventFilterComboBoxContainer(widget, event);
        }
    }

    // fallback
    return ParentStyleClass::eventFilter(object, event);
}

//____________________________________________________________________________
bool Style::eventFilterPageViewHeader(QWidget *widget, QEvent *event)
{
    if (event->type() == QEvent::Paint) {
        QPainter painter(widget);
        painter.setBrush(_toolsArea->palette().color(widget->isActiveWindow() ? QPalette::Active : QPalette::Inactive, QPalette::Window));
        painter.setPen(Qt::NoPen);
        painter.drawRect(widget->rect());
    }

    return false;
}

//____________________________________________________________________________
bool Style::eventFilterScrollArea(QWidget *widget, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Paint: {
        // get scrollarea viewport
        auto scrollArea(qobject_cast<QAbstractScrollArea *>(widget));
        QWidget *viewport;
        if (!(scrollArea && (viewport = scrollArea->viewport()))) {
            break;
        }

        // A layout card is the surface of the view on it, and the sidebar
        // card is painted as its frame.
        if (scrollArea->property(LayoutCardViewProperty).isValid() || BigPrivate::isLayoutSidebar(scrollArea)) {
            break;
        }

        // The viewport of a content view is left clear; its surface is
        // painted here, replacing the window's plane over a translucent window.
        if (BigPrivate::paintsTranslucentViewport(scrollArea)) {
            QPainter painter(scrollArea);
            QColor base = viewport->palette().color(viewport->backgroundRole());
            if (_renderer->hasAlphaChannel(scrollArea->window())) {
                painter.setCompositionMode(QPainter::CompositionMode_Source);
                base.setAlphaF(base.alphaF() * AdwaitaMetrics::windowOpacity());
            }
            painter.fillRect(static_cast<QPaintEvent *>(event)->rect() & viewport->geometry(), base);
        }

        // A navigation sidebar shows through its viewport onto the plane GTK
        // gives its sidebars. KFilePlacesView fills its viewport with a
        // transparent colour.
        const QColor sidebar =
            BigPrivate::sidebarFill(_toolsArea->palette().color(scrollArea->isActiveWindow() ? QPalette::Active : QPalette::Inactive, QPalette::Window));
        const bool clearViewport = !viewport->autoFillBackground() || viewport->palette().color(viewport->backgroundRole()).alpha() == 0;
        if (sidebar.alpha() > 0 && clearViewport && scrollArea->property(PropertyNames::sidePanelView).toBool() && scrollArea->styleSheet().isEmpty()) {
            QPainter painter(scrollArea);
            // Over a window translucent now, the sidebar replaces the plane rather
            // than adding to it, so it shows its own opacity.
            if (_renderer->hasAlphaChannel(scrollArea->window()) && AdwaitaMetrics::windowOpacity() < 1.0) {
                painter.setCompositionMode(QPainter::CompositionMode_Source);
            }
            painter.fillRect(static_cast<QPaintEvent *>(event)->rect(), sidebar);
            break;
        }

        // Qt holds each scroll bar in a container of its own.
        QList<QWidget *> children;
        if (!widget->inherits("QComboBoxListView")) {
            for (auto scrollBar : {scrollArea->verticalScrollBar(), scrollArea->horizontalScrollBar()}) {
                if (scrollBar->parentWidget()->isVisible()) {
                    children.append(scrollBar->parentWidget());
                }
            }
        }

        if (children.empty()) {
            break;
        }
        if (!scrollArea->styleSheet().isEmpty()) {
            break;
        }

        // make sure proper background is rendered behind the containers
        QPainter painter(scrollArea);
        painter.setClipRegion(static_cast<QPaintEvent *>(event)->region());

        painter.setPen(Qt::NoPen);

        // decide background color
        const QPalette::ColorRole role(viewport->backgroundRole());
        QColor background;
        if (role == QPalette::Window && hasAlteredBackground(viewport)) {
            background = _renderer->frameBackgroundColor(viewport->palette());
        } else {
            background = viewport->palette().color(role);
        }
        // The scroll bars of a content view lie on its surface.
        if (BigPrivate::paintsTranslucentViewport(scrollArea)) {
            painter.setCompositionMode(QPainter::CompositionMode_Source);
            background.setAlphaF(background.alphaF() * AdwaitaMetrics::windowOpacity());
        }
        painter.setBrush(background);

        // render
        for (auto *child : std::as_const(children)) {
            painter.drawRect(child->geometry());
        }

    } break;

    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseMove: {
        // case event
        QMouseEvent *mouseEvent(static_cast<QMouseEvent *>(event));

        // get frame framewidth
        const int frameWidth(pixelMetric(PM_DefaultFrameWidth, nullptr, widget));

        // We would just send it to where we were before, stop.
        // NOTE: From Qt 6.9 sending the event will lead to infinite recursion!
        if (!frameWidth) {
            return false;
        }

        // find list of scrollbars
        QList<QScrollBar *> scrollBars;
        if (auto scrollArea = qobject_cast<QAbstractScrollArea *>(widget)) {
            if (scrollArea->horizontalScrollBarPolicy() != Qt::ScrollBarAlwaysOff) {
                scrollBars.append(scrollArea->horizontalScrollBar());
            }
            if (scrollArea->verticalScrollBarPolicy() != Qt::ScrollBarAlwaysOff) {
                scrollBars.append(scrollArea->verticalScrollBar());
            }

        } else if (widget->inherits("KTextEditor::View")) {
            scrollBars = widget->findChildren<QScrollBar *>();
        }

        // loop over found scrollbars
        for (QScrollBar *scrollBar : std::as_const(scrollBars)) {
            if (!(scrollBar && scrollBar->isVisible() && scrollBar->isEnabled())) {
                continue;
            }

            QPoint offset;
            if (scrollBar->orientation() == Qt::Horizontal) {
                offset = QPoint(0, frameWidth);
            } else {
                offset = QPoint(QApplication::isLeftToRight() ? frameWidth : -frameWidth, 0);
            }

            // map position to scrollarea
            QPoint position(scrollBar->mapFrom(widget, mouseEvent->pos() - offset));

            // check if contains
            if (!scrollBar->rect().contains(position)) {
                continue;
            }

            // copy event, send and return
            QMouseEvent copy(mouseEvent->type(),
                             position,
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
                             QCursor::pos(),
#endif
                             mouseEvent->button(),
                             mouseEvent->buttons(),
                             mouseEvent->modifiers());

            QCoreApplication::sendEvent(scrollBar, &copy);
            event->setAccepted(true);
            return true;
        }

        break;
    }

    default:
        break;
    }

    return ParentStyleClass::eventFilter(widget, event);
}

//_________________________________________________________
bool Style::eventFilterComboBoxContainer(QWidget *widget, QEvent *event)
{
    if (event->type() == QEvent::Paint) {
        QPainter painter(widget);
        auto paintEvent = static_cast<QPaintEvent *>(event);
        painter.setClipRegion(paintEvent->region());

        const auto rect(widget->rect());
        const auto &palette(widget->palette());
        const auto background(palette.color(QPalette::Button));
        const auto outline(_renderer->popoverOutline(palette));

        const bool hasAlpha(_renderer->hasAlphaChannel(widget));
        if (hasAlpha) {
            painter.setCompositionMode(QPainter::CompositionMode_Source);
        }
        _renderer->renderMenuFrame(&painter, rect, background, outline, hasAlpha, Qt::Edges(), AdwaitaMetrics::popoverRadius());
    }

    return false;
}

//____________________________________________________________________________
void Style::repaintToolsAreaOnActivation(QWidget *window, QEvent *event) const
{
    // Qt repaints a widget on activation only when its own palette changes with
    // it; the window paints the tools area, and the sidebars that take its tone,
    // from the tools palette, which follows the title bar.
    if ((event->type() != QEvent::WindowActivate && event->type() != QEvent::WindowDeactivate) || window->window() != window) {
        return;
    }
    const QPalette &tools = _toolsArea->palette();
    if (tools.color(QPalette::Active, QPalette::Window) != tools.color(QPalette::Inactive, QPalette::Window)) {
        window->update();
    }
}

//____________________________________________________________________________
bool Style::eventFilterMainWindow(QMainWindow *mw, QEvent *event)
{
    repaintToolsAreaOnActivation(mw, event);
    if (event->type() == QEvent::Paint && mw && mw->window() == mw) {
        QPainter painter(mw);
        painter.setClipRegion(static_cast<QPaintEvent *>(event)->region());
        drawMainWindow(&painter, mw);
    }
    return ParentStyleClass::eventFilter(mw, event);
}

//____________________________________________________________________________
void Style::updateTitleBarTonePalette(QWidget *window) const
{
    // A window without bars of its own lies, all of it, in its title bar's
    // tone, as a GTK dialog's body continues its flat header bar. A window the
    // program dresses in a palette other than the scheme's keeps it.
    const QVariant stored = window->property(TitleBarTonePaletteProperty);
    const QPalette original = stored.isValid() ? stored.value<QPalette>().resolve(qApp->palette()) : window->palette();
    const QColor schemeWindow = KColorScheme(QPalette::Active, KColorScheme::Window, _renderer->colorSchemeConfig()).background().color();
    // A bar whose tone the window's text does not read on, active or inactive,
    // leaves the window's own; disabled text is dim by design.
    const bool readable = std::ranges::all_of(std::array{QPalette::Active, QPalette::Inactive}, [&](QPalette::ColorGroup group) {
        QColor tone = _toolsArea->palette().color(group, QPalette::Window);
        tone.setAlpha(255);
        return BigPrivate::contrastRatio(original.color(group, QPalette::WindowText), tone) >= 4.5;
    });
    if (!BigPrivate::windowBars(window).isEmpty() || original.color(QPalette::Active, QPalette::Window) != schemeWindow || !readable) {
        if (stored.isValid()) {
            BigPrivate::setStylePalette(window, original);
            window->setProperty(TitleBarTonePaletteProperty, QVariant());
        }
        return;
    }
    if (!stored.isValid()) {
        window->setProperty(TitleBarTonePaletteProperty, original);
    }
    QPalette palette = original;
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        // The window's opacity is its painter's to give.
        QColor plane = _toolsArea->palette().color(group, QPalette::Window);
        plane.setAlpha(255);
        palette.setColor(group, QPalette::Window, plane);
    }
    BigPrivate::setStylePalette(window, palette);
}

//____________________________________________________________________________
bool Style::eventFilterDialog(QDialog *dialog, QEvent *event)
{
    repaintToolsAreaOnActivation(dialog, event);
    if (event->type() == QEvent::Paint) {
        QPainter painter(dialog);
        painter.setClipRegion(static_cast<QPaintEvent *>(event)->region());
        drawDialog(&painter, dialog);
    }
    return ParentStyleClass::eventFilter(dialog, event);
}

//____________________________________________________________________________
void Style::updateLayoutCard(QFrame *frame) const
{
    const auto card = BigPrivate::layoutCard(frame);
    const bool wasCard = frame->property(LayoutCardProperty).toBool();
    if (!card && !wasCard) {
        return;
    }
    if (card.has_value() != wasCard) {
        frame->setProperty(LayoutCardProperty, card ? QVariant(true) : QVariant());
    }
    // Views polished before they lay on the card, and views left by it.
    if (card.has_value() != wasCard) {
        const auto views = frame->findChildren<QAbstractScrollArea *>();
        for (auto *view : views) {
            if (!card) {
                BigPrivate::restoreLayoutCardView(view);
                // Off the card, the view follows its window's translucency again.
                updateTranslucentPlanes(view);
            } else if (BigPrivate::isLayoutCardView(view)) {
                BigPrivate::clearLayoutCardView(view);
            }
        }
    }
    if (frame->contentsMargins() != (card ? card->margins : QMargins())) {
        // QFrame asks for SE_ShapedFrameContents again.
        frame->setFrameStyle(frame->frameStyle());
    }
}

void Style::drawMainWindow(QPainter *painter, const QMainWindow *mw) const
{
    const bool plane = BigPrivate::hasLayoutSidebar(mw);
    QColor windowColor =
        plane ? AdwaitaMetrics::layoutRecipe().plane : mw->palette().color(mw->isActiveWindow() ? QPalette::Active : QPalette::Inactive, QPalette::Window);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const bool hasAlpha(_renderer->hasAlphaChannel(mw));
    if (hasAlpha) {
        painter->setCompositionMode(QPainter::CompositionMode_Source);
        windowColor.setAlphaF(AdwaitaMetrics::windowOpacity());
        blurBehindTranslucentWindow(mw);
    }
#endif

    const QRect rect = _toolsArea->toolsAreaRect(*mw);
    if (rect.height() == 0) {
        auto bg = mw->rect();
        painter->setPen(Qt::NoPen);
        painter->setBrush(windowColor);
        painter->drawRect(bg);
    } else {
        auto bg = mw->rect();
        bg.setTop(rect.height() - 1);

        painter->setPen(Qt::NoPen);
        painter->setBrush(windowColor);
        painter->drawRect(bg);
        drawToolsAreaBackground(painter, mw, rect, plane);
    }
    // Bars down the sides take the tools area's tone, opaque: the blur
    // behind a translucent tools area covers only its band under the title.
    const QList<QRect> sides = _toolsArea->sideToolBarRects(*mw);
    if (!sides.isEmpty()) {
        QColor side = plane ? AdwaitaMetrics::layoutRecipe().plane
                            : _toolsArea->palette().color(mw->isActiveWindow() ? QPalette::Active : QPalette::Inactive, QPalette::Window);
        side.setAlpha(255);
        painter->setPen(Qt::NoPen);
        painter->setBrush(side);
        for (const QRect &rect : sides) {
            painter->drawRect(rect);
        }
    }
}

//* A translucent window lets the desktop through everywhere, so the blur covers
//* all of it, inside the rounded corners the decoration gives its foot.
void Style::blurBehindTranslucentWindow(const QWidget *window) const
{
    if (AdwaitaMetrics::windowOpacity() >= 1.0 || !_renderer->decorationConfig()->blurTransparentTitleBars()
        || !(window->testAttribute(Qt::WA_WState_Created) || window->internalWinId()) || !window->windowHandle()) {
        return;
    }
    const bool square = window->isMaximized() || window->isFullScreen();
    const int radius = square ? 0 : qRound(_renderer->decorationConfig()->windowCornerRadius());
    const QRect rect = window->rect();
    // Painting happens far more often than the shape changes.
    QWindow *handle = window->windowHandle();
    if (handle->property(WindowBlurRectProperty).toRect() == rect && handle->property(WindowBlurRadiusProperty).toInt() == radius) {
        return;
    }
    handle->setProperty(WindowBlurRectProperty, rect);
    handle->setProperty(WindowBlurRadiusProperty, radius);

    QRegion region(rect);
    if (radius > 0) {
        const QRect left(rect.left(), rect.bottom() - radius + 1, radius, radius);
        const QRect right(rect.right() - radius + 1, rect.bottom() - radius + 1, radius, radius);
        const QRegion leftRound(QRect(left.topLeft(), QSize(2 * radius, 2 * radius)).translated(0, -radius), QRegion::Ellipse);
        const QRegion rightRound(QRect(right.topLeft(), QSize(2 * radius, 2 * radius)).translated(-radius, -radius), QRegion::Ellipse);
        region = region.subtracted(QRegion(left)).subtracted(QRegion(right));
        region += leftRound.intersected(QRegion(left));
        region += rightRound.intersected(QRegion(right));
    }
    KWindowEffects::enableBlurBehind(handle, true, region);
}

void Style::drawDialog(QPainter *painter, const QDialog *dialog) const
{
    QColor windowColor = dialog->palette().color(dialog->isActiveWindow() ? QPalette::Active : QPalette::Inactive, QPalette::Window);
    painter->setCompositionMode(QPainter::CompositionMode_Source);
    if (_renderer->hasAlphaChannel(dialog)) {
        windowColor.setAlphaF(AdwaitaMetrics::windowOpacity());
        blurBehindTranslucentWindow(dialog);
    }

    int toolsHeight = 0;
    const auto bars = BigPrivate::windowBars(dialog);
    if (!bars.isEmpty()) {
        const auto vLayout = static_cast<const QVBoxLayout *>(dialog->layout());
        for (const QWidget *bar : bars) {
            toolsHeight += bar->height() + (qobject_cast<const QToolBar *>(bar) ? vLayout->spacing() : 0);
        }
        if (toolsHeight > 0) {
            // The layout's top margin and the separator.
            toolsHeight += 1 + vLayout->contentsMargins().top();
        }
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(windowColor);
    painter->drawRect(dialog->rect().adjusted(0, toolsHeight, 0, 0));
    if (toolsHeight > 0) {
        drawToolsAreaBackground(painter, dialog, QRect(0, 0, dialog->width(), toolsHeight));
    }
}

void Style::drawToolsAreaBackground(QPainter *painter, const QWidget *w, const QRect &rect, bool plane) const
{
    if (!(qobject_cast<const QMainWindow *>(w) || qobject_cast<const QDialog *>(w))) {
        return;
    }

    const QPalette &toolsPalette = _toolsArea->palette();
    QBrush color = toolsPalette.brush(w->isActiveWindow() ? QPalette::Active : QPalette::Inactive, QPalette::Window);
    if (plane) {
        // The bars lie flat on the layout's plane, at the title bar's opacity.
        QColor planeColor = AdwaitaMetrics::layoutRecipe().plane;
        planeColor.setAlpha(color.color().alpha());
        color = planeColor;
    }

    if (_renderer->decorationConfig()->applyOpacityToHeader() && color.color().alpha() < 255) {
        const bool maximized = w->isMaximized() || w->isFullScreen();
        if (maximized && titleBarAlpha(*_renderer->decorationConfig(), w->isActiveWindow(), true, AdwaitaMetrics::opaqueSurfaces()) == 255) {
            QColor colorWithoutAlpha = color.color();
            colorWithoutAlpha.setAlpha(255);
            color.setColor(colorWithoutAlpha);
        } else if (_renderer->decorationConfig()->blurTransparentTitleBars()
                   && !(_renderer->hasAlphaChannel(w) && AdwaitaMetrics::windowOpacity() < 1.0)) { // apply blur to tools area; a translucent window blurs whole
            if (w->testAttribute(Qt::WA_WState_Created) || w->internalWinId()) {
                // The blur renderer blurs whole windows; the tools area needs a
                // region. Painting happens far more often than it changes.
                w->winId(); // force creation of the window handle
                QWindow *handle = w->windowHandle();
                if (handle->property(ToolsAreaBlurRectProperty).toRect() != rect) {
                    handle->setProperty(ToolsAreaBlurRectProperty, rect);
                    KWindowEffects::enableBlurBehind(handle, true, rect);
                }
            }
        }
    }
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawRect(rect);

    // Adwaita has no separator under the tools area.
    if (AdwaitaMetrics::functionalDepthEnabled() && !plane) {
        _renderer->renderDepthShelf(painter, QRectF(rect));
    }
    return;
}

//____________________________________________________________________________
bool Style::eventFilterDockWidget(QDockWidget *dockWidget, QEvent *event)
{
    if (event->type() == QEvent::Show && dockWidget->isFloating()) {
        if (!dockWidget->property(DockMaskProperty).isValid()) {
            dockWidget->setProperty(DockMaskProperty, QVariant::fromValue(dockWidget->mask()));
        }
        setTranslucentBackground(dockWidget);
        dockWidget->clearMask();
    }

    if (event->type() == QEvent::Paint && dockWidget->isFloating()) {
        // create painter and clip
        QPainter painter(dockWidget);
        QPaintEvent *paintEvent = static_cast<QPaintEvent *>(event);
        painter.setClipRegion(paintEvent->region());

        // store palette and set colors
        const auto &palette(dockWidget->palette());
        const auto background = palette.color(QPalette::Button);
        const auto outline = KColorUtils::mix(background, palette.color(QPalette::ButtonText), AdwaitaMetrics::BorderAlpha);

        // store rect
        const auto rect(dockWidget->rect());

        // render
        _renderer->renderMenuFrame(&painter, rect, background, outline, true, {}, AdwaitaMetrics::popoverRadius());
    }

    return false;
}

//____________________________________________________________________________
bool Style::eventFilterMdiSubWindow(QMdiSubWindow *subWindow, QEvent *event)
{
    if (event->type() == QEvent::Paint) {
        QPainter painter(subWindow);
        QPaintEvent *paintEvent(static_cast<QPaintEvent *>(event));
        painter.setClipRegion(paintEvent->region());

        const auto rect(subWindow->rect());
        const auto background(subWindow->palette().color(QPalette::Window));

        if (subWindow->isMaximized()) {
            // full painting
            painter.setPen(Qt::NoPen);
            painter.setBrush(background);
            painter.drawRect(rect);

        } else {
            // framed painting
            _renderer->renderMenuFrame(&painter, rect, background, QColor());
        }
    }

    // continue with normal painting
    return false;
}

//____________________________________________________________________________
bool Style::eventFilterCommandLinkButton(QCommandLinkButton *button, QEvent *event)
{
    const bool isAdwaitaFlat = button->isFlat();

    if (event->type() == QEvent::Paint) {
        // painter
        QPainter painter(button);
        painter.setClipRegion(static_cast<QPaintEvent *>(event)->region());

        // option
        QStyleOptionButton option;
        option.initFrom(button);
        option.features |= QStyleOptionButton::CommandLinkButton;
        if (isAdwaitaFlat) {
            option.features |= QStyleOptionButton::Flat;
        }
        option.text = QString();
        option.icon = QIcon();

        if (button->isChecked()) {
            option.state |= State_On;
        }
        if (button->isDown()) {
            option.state |= State_Sunken;
        }

        // state
        const State &state(option.state);
        const bool enabled(state & State_Enabled);

        QPalette paintPalette(button->palette());
        if (isAdwaitaFlat && !enabled) {
            paintPalette.setCurrentColorGroup(QPalette::Active);
            painter.setOpacity(AdwaitaMetrics::DisabledOpacity);
        }
        option.palette = paintPalette;

        // frame
        if (isAdwaitaFlat) {
            _animations->widgetStateEngine().updateState(button, AnimationHover, button->underMouse() && enabled);
            _animations->widgetStateEngine().updateState(button, AnimationFocus, button->isDown() && enabled);
            const qreal hoverOpacity = _animations->widgetStateEngine().isAnimated(button, AnimationHover)
                ? _animations->widgetStateEngine().opacity(button, AnimationHover)
                : enabled && button->underMouse() ? 1.0
                                                  : 0.0;
            const qreal pressedOpacity = _animations->widgetStateEngine().isAnimated(button, AnimationFocus)
                ? _animations->widgetStateEngine().opacity(button, AnimationFocus)
                : enabled && button->isDown() ? 1.0
                                              : 0.0;
            const bool hasVisualFocus = enabled && button->hasFocus() && button->property(ButtonVisualFocusProperty).toBool();
            _animations->widgetStateEngine().updateVisualFocus(button, hasVisualFocus);
            const qreal animatedFocusOpacity = _animations->widgetStateEngine().visualFocusOpacity(button);
            const qreal focusOpacity = animatedFocusOpacity == AnimationData::OpacityInvalid ? (hasVisualFocus ? 1.0 : 0.0) : animatedFocusOpacity;
            const qreal hoverAlpha = AdwaitaMetrics::BoxedRowHoverOverlayAlpha * hoverOpacity;
            const qreal overlayAlpha = hoverAlpha + (AdwaitaMetrics::ViewPressedOverlayAlpha - hoverAlpha) * pressedOpacity;
            if (overlayAlpha > 0) {
                painter.save();
                painter.setRenderHint(QPainter::Antialiasing, true);
                painter.setPen(Qt::NoPen);
                painter.setBrush(_renderer->alphaColor(paintPalette.color(QPalette::ButtonText), overlayAlpha));
                const QRectF frameRect = QRectF(option.rect).adjusted(0, 0, -1, -1);
                painter.drawRoundedRect(frameRect, AdwaitaMetrics::cardRadius(), AdwaitaMetrics::cardRadius());
                painter.restore();
            }
            _renderer->renderFocusRing(&painter, option.rect, paintPalette, focusOpacity, AdwaitaMetrics::cardRadius());
        } else {
            drawControl(QStyle::CE_PushButton, &option, &painter, button);
        }

        // offset
        const int margin = isAdwaitaFlat ? AdwaitaMetrics::ActionRowHorizontalPadding : Metrics::Button_MarginWidth + Metrics::Frame_FrameWidth;
        QPoint offset(margin, margin);

        // icon
        if (!button->icon().isNull()) {
            const auto pixmapSize(button->icon().actualSize(button->iconSize()));
            const int pixmapY = isAdwaitaFlat || button->description().isEmpty() ? (button->height() - pixmapSize.height()) / 2 : offset.y();
            const QRect pixmapRect(QPoint(offset.x(), pixmapY), pixmapSize);
            const qreal dpr = _renderer->devicePixelRatio(&painter);
            const QPixmap pixmap(_renderer->coloredIcon(button->icon(),
                                                        paintPalette,
                                                        pixmapSize,
                                                        dpr,
                                                        enabled || isAdwaitaFlat ? QIcon::Normal : QIcon::Disabled,
                                                        button->isChecked() ? QIcon::On : QIcon::Off));
            drawItemPixmap(&painter, pixmapRect, Qt::AlignCenter, pixmap);

            offset.rx() += pixmapSize.width() + (isAdwaitaFlat ? AdwaitaMetrics::ActionRowItemSpacing : Metrics::Button_ItemSpacing);
        }

        // text rect
        QRect textRect(offset, QSize(button->size().width() - offset.x() - margin, button->size().height() - 2 * margin));
        const QPalette::ColorRole textRole = QPalette::ButtonText;
        if (!button->text().isEmpty()) {
            QFont font(button->font());
            painter.setFont(font);
            if (button->description().isEmpty()) {
                drawItemText(&painter,
                             textRect,
                             Qt::AlignLeft | Qt::AlignVCenter | Qt::TextHideMnemonic,
                             paintPalette,
                             enabled || isAdwaitaFlat,
                             button->text(),
                             textRole);

            } else {
                drawItemText(&painter,
                             textRect,
                             Qt::AlignLeft | Qt::AlignTop | Qt::TextHideMnemonic,
                             paintPalette,
                             enabled || isAdwaitaFlat,
                             button->text(),
                             textRole);
                textRect.setTop(textRect.top() + QFontMetrics(font).height());
            }

            painter.setFont(button->font());
        }

        if (!button->description().isEmpty()) {
            QPalette descriptionPalette(paintPalette);
            if (isAdwaitaFlat) {
                const QFont descriptionFont = BigPrivate::scaledFont(button->font(), AdwaitaMetrics::SubtitleFontScale);
                painter.setFont(descriptionFont);
                descriptionPalette.setColor(QPalette::ButtonText,
                                            BigPrivate::readableDimmedText(paintPalette.color(QPalette::ButtonText), paintPalette.color(QPalette::Button)));
            }
            drawItemText(&painter,
                         textRect,
                         Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                         descriptionPalette,
                         enabled || isAdwaitaFlat,
                         button->description(),
                         textRole);
        }

        return true;
    }

    // continue with normal painting
    return false;
}

//_____________________________________________________________________
void Style::configurationChanged()
{
    // Signals come in bursts, one for each kind of change; one reload covers them.
    _configurationReparsePending = true;
    scheduleConfigurationReload();
}

//_____________________________________________________________________
void Style::loadGlobalAnimationSettings()
{
    const KConfigGroup styleGroup(KSharedConfig::openConfig(QStringLiteral("big-qt-themerc")), QStringLiteral("Style"));
    // Read raw, as the setter below overwrites the stored value; bounded as the
    // kcfg bounds it.
    const int configuredDuration = std::clamp(styleGroup.readEntry("AnimationsDuration", AdwaitaMetrics::AnimationDuration), 0, 5000);
    const qreal durationFactor = animationDurationFactor(KSharedConfig::openConfig());
    const int effectiveDuration = qRound(configuredDuration * durationFactor);
    const bool motion = durationFactor > 0 && !reducedMotion();

    StyleConfigData::setAnimationsDuration(qMax(0, effectiveDuration));
    StyleConfigData::setAnimationsEnabled(styleGroup.readEntry("AnimationsEnabled", true) && effectiveDuration > 0 && motion);
    StyleConfigData::setProgressBarAnimated(styleGroup.readEntry("ProgressBarAnimated", true) && motion);
}

//____________________________________________________________________
QIcon Style::standardIconImplementation(StandardPixmap standardPixmap, const QStyleOption *option, const QWidget *widget) const
{
    // lookup cache
    if (_iconCache.contains(standardPixmap)) {
        return _iconCache.value(standardPixmap);
    }

    QIcon icon;
    switch (standardPixmap) {
    case SP_TitleBarNormalButton:
    case SP_TitleBarMinButton:
    case SP_TitleBarMaxButton:
    case SP_TitleBarCloseButton:
    case SP_DockWidgetCloseButton:
        icon = titleBarButtonIcon(standardPixmap, option, widget);
        break;

    case SP_ToolBarHorizontalExtensionButton:
    case SP_ToolBarVerticalExtensionButton:
        icon = toolBarExtensionIcon(standardPixmap, option, widget);
        break;

#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    // libadwaita's tab bar scrolls with the symbolic arrows of the icon theme.
    case SP_TabScrollLeftButton:
        icon = QIcon::fromTheme(QStringLiteral("go-previous-symbolic"));
        break;
    case SP_TabScrollRightButton:
        icon = QIcon::fromTheme(QStringLiteral("go-next-symbolic"));
        break;
    case SP_TabScrollUpButton:
        icon = QIcon::fromTheme(QStringLiteral("go-up-symbolic"));
        break;
    case SP_TabScrollDownButton:
        icon = QIcon::fromTheme(QStringLiteral("go-down-symbolic"));
        break;
#endif

    default:
        break;
    }

    if (icon.isNull()) {
        // do not cache parent style icon, since it may change at runtime
        return ParentStyleClass::standardIcon(standardPixmap, option, widget);
    } else {
        const_cast<IconCache *>(&_iconCache)->insert(standardPixmap, icon);
        return icon;
    }
}

//_____________________________________________________________________
void Style::scheduleConfigurationReload()
{
    if (_configurationReloadPending) {
        return;
    }

    _configurationReloadPending = true;
    QTimer::singleShot(0, this, [this]() {
        _configurationReloadPending = false;
        if (_configurationReparsePending) {
            _configurationReparsePending = false;
            StyleConfigData::self()->load();
        }
        loadConfiguration();
    });
}

//_____________________________________________________________________
void Style::loadConfiguration()
{
    _configurationLoaded = true;
    _renderer->loadConfig();
    applyContrastPalette();

    // Entries below derive their fill from the planes these set.
    _toolsArea->configUpdated();
    // Every window may take or lose the tone under the new colors.
    for (QWidget *window : qApp->topLevelWidgets()) {
        if (window->isVisible() && BigPrivate::takesTitleBarTone(window)) {
            updateTitleBarTonePalette(window);
        }
    }

    for (QWidget *widget : qApp->allWidgets()) {
        const QVariant originalSelectionPalette = widget->property(TextSelectionPaletteProperty);
        if (originalSelectionPalette.isValid()) {
            const QPalette inheritedPalette = widget->parentWidget() ? widget->parentWidget()->palette() : qApp->palette();
            BigPrivate::setStylePalette(widget, originalSelectionPalette.value<QPalette>().resolve(inheritedPalette));
            widget->setProperty(TextSelectionPaletteProperty, QVariant());
        }
        BigPrivate::updateTextSelectionPalette(widget, widget->hasFocus());

        if (auto spinBox = qobject_cast<QAbstractSpinBox *>(widget)) {
            if (auto editor = spinBox->findChild<QLineEdit *>(QString(), Qt::FindDirectChildrenOnly)) {
                const QVariant originalEditorPalette = editor->property(SpinBoxEditorPaletteProperty);
                if (originalEditorPalette.isValid()) {
                    BigPrivate::setStylePalette(editor, originalEditorPalette.value<QPalette>().resolve(spinBox->palette()));
                    editor->setProperty(SpinBoxEditorPaletteProperty, QVariant());
                }
            }
            updateSpinBoxEditorPalette(spinBox);
        }
        // Views and Dolphin's status bar follow their window turning translucent
        // or opaque; a window opened opaque keeps no alpha channel until reopened.
        if (widget->property(TranslucentPlaneProperty).toBool()) {
            updateTranslucentPlanes(widget);
        }
    }

    // Menus a program built before the change, such as a menu bar's, follow
    // the menu opacity; one never shown has no surface yet and waits for it.
    for (QWidget *widget : qApp->allWidgets()) {
        auto menu = qobject_cast<QMenu *>(widget);
        if (!menu || !_renderer->hasAlphaChannel(menu)) {
            continue;
        }
        if (AdwaitaMetrics::menuOpacity() < 1.0) {
            _blurRegions->registerWidget(menu);
        } else {
            _blurRegions->unregisterWidget(menu);
            if (menu->windowHandle()) {
                KWindowEffects::enableBlurBehind(menu->windowHandle(), false);
            }
        }
    }

    // Windows already open follow the blur switch, and high contrast or a
    // compositor without blur, which paint them opaque: the next paint asks
    // for blur again where it is on.
    for (QWidget *window : qApp->topLevelWidgets()) {
        QWindow *handle = window->windowHandle();
        if (!handle) {
            continue;
        }
        handle->setProperty(ToolsAreaBlurRectProperty, QVariant());
        if (!_renderer->hasAlphaChannel(window)) {
            continue;
        }
        handle->setProperty(WindowBlurRectProperty, QVariant());
        if (!_renderer->decorationConfig()->blurTransparentTitleBars() || AdwaitaMetrics::opaqueSurfaces()) {
            KWindowEffects::enableBlurBehind(handle, false);
        }
        window->update();
    }

    loadGlobalAnimationSettings();

    // reinitialize engines
    _animations->setupEngines();
    _windowDrag->initialize();

    // mnemonics
    _mnemonics->setMode(StyleConfigData::mnemonicsMode());

    // splitter proxy
    _splitterFactory->setEnabled(StyleConfigData::splitterProxyEnabled());

    // reset shadow tiles
    _windowShadows->loadConfig();

    // set mdiwindow factory shadow tiles
    _mdiWindowShadowFactory->setWindowShadows(_windowShadows.get());

    // clear icon cache
    _iconCache.clear();

    // frame focus
    if (StyleConfigData::viewDrawFocusIndicator()) {
        _frameFocusPrimitive = &Style::drawFrameFocusRectPrimitive;
    } else {
        _frameFocusPrimitive = &Style::emptyPrimitive;
    }

    // These modes change control sizes, and the layout the frames of its cards,
    // which a widget asks for again only on a style change.
    const int sizingModes = (AdwaitaMetrics::isAdwaitaCompactMode() ? 1 : 0) | (AdwaitaMetrics::raisedRoom() ? 2 : 0) | (StyleConfigData::layout() << 2);
    if (_sizingModes != -1 && sizingModes != _sizingModes) {
        for (QWidget *widget : qApp->allWidgets()) {
            QEvent styleChange(QEvent::StyleChange);
            QCoreApplication::sendEvent(widget, &styleChange);
        }
        for (QWidget *widget : qApp->allWidgets()) {
            if (auto frame = qobject_cast<QFrame *>(widget)) {
                updateLayoutCard(frame);
            }
        }
    }
    _sizingModes = sizingModes;

    // A text field reads its caret width on a style change, and only there;
    // other widgets are left alone, since the event hides a focus frame.
    if (_caretContrast != -1 && _caretContrast != int(AdwaitaMetrics::highContrast())) {
        for (QWidget *widget : qApp->allWidgets()) {
            if (qobject_cast<QLineEdit *>(widget) || qobject_cast<QTextEdit *>(widget) || qobject_cast<QPlainTextEdit *>(widget)) {
                QEvent styleChange(QEvent::StyleChange);
                QCoreApplication::sendEvent(widget, &styleChange);
            }
        }
    }
    _caretContrast = AdwaitaMetrics::highContrast();
}

//___________________________________________________________________________________________________________________
QRect Style::pushButtonContentsRect(const QStyleOption *option, const QWidget *) const
{
    auto rect = insideMargin(option->rect, Metrics::Frame_FrameWidth);
    if (AdwaitaMetrics::raisedRoom()) {
        const auto buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool flat = buttonOption && (buttonOption->features & QStyleOptionButton::Flat);
        rect = AdwaitaMetrics::depthContentRect(rect, !flat);
    }
    return rect;
}

//___________________________________________________________________________________________________________________
QRect Style::checkBoxContentsRect(const QStyleOption *option, const QWidget *) const
{
    return visualRect(option, option->rect.adjusted(Metrics::CheckBox_Size + Metrics::CheckBox_ItemSpacing, 0, 0, 0));
}

//___________________________________________________________________________________________________________________
QRect Style::lineEditContentsRect(const QStyleOption *option, const QWidget *widget) const
{
    // cast option and check
    const auto frameOption(qstyleoption_cast<const QStyleOptionFrame *>(option));
    if (!frameOption) {
        return option->rect;
    }

    // check flatness
    const bool flat(frameOption->lineWidth == 0);
    if (flat) {
        return option->rect;
    }

    // copy rect and take out margins
    auto rect(option->rect);

    // take out margins if there is enough room
    const int frameWidth = Metrics::LineEdit_FrameWidth;
    if (rect.height() >= option->fontMetrics.height() + 2 * frameWidth) {
        return insideMargin(rect, frameWidth);
    } else {
        return rect;
    }
}

//___________________________________________________________________________________________________________________
QRect Style::progressBarGrooveRect(const QStyleOption *option, const QWidget *widget) const
{
    // cast option and check
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return option->rect;
    }

    // get flags and orientation
    const bool textVisible(progressBarOption->textVisible);
    const bool busy(progressBarOption->minimum == 0 && progressBarOption->maximum == 0);
    const bool horizontal(BigPrivate::isProgressBarHorizontal(progressBarOption));

    // copy rectangle and adjust
    auto rect(option->rect);
    const int frameWidth(pixelMetric(PM_DefaultFrameWidth, option, widget));
    if (horizontal) {
        rect = insideMargin(rect, frameWidth, 0);
    } else {
        rect = insideMargin(rect, 0, frameWidth);
    }

    if (textVisible && !busy && horizontal) {
        auto textRect(subElementRect(SE_ProgressBarLabel, option, widget));
        textRect = visualRect(option, textRect);
        rect.setRight(textRect.left() - Metrics::ProgressBar_ItemSpacing - 1);
        rect = visualRect(option, rect);
        rect = centerRect(rect, rect.width(), Metrics::ProgressBar_Thickness);

    } else if (horizontal) {
        rect = centerRect(rect, rect.width(), Metrics::ProgressBar_Thickness);

    } else {
        rect = centerRect(rect, Metrics::ProgressBar_Thickness, rect.height());
    }

    return rect;
}

//___________________________________________________________________________________________________________________
QRect Style::progressBarContentsRect(const QStyleOption *option, const QWidget *widget) const
{
    // cast option and check
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return QRect();
    }

    // get groove rect
    const auto rect(progressBarGrooveRect(option, widget));

    // in busy mode, grooveRect is used
    const bool busy(progressBarOption->minimum == 0 && progressBarOption->maximum == 0);
    if (busy) {
        return rect;
    }

    // get orientation
    const bool horizontal(BigPrivate::isProgressBarHorizontal(progressBarOption));

    // check inverted appearance
    bool reverse = (horizontal && (option->direction == Qt::RightToLeft)) || !horizontal;
    if (progressBarOption->invertedAppearance) {
        reverse = !reverse;
    }

    // get progress and steps
    const int progress(progressBarOption->progress - progressBarOption->minimum);
    const int steps(qMax(progressBarOption->maximum - progressBarOption->minimum, 1));

    // Calculate width fraction
    const qreal position = qreal(progress) / qreal(steps);

    // convert the pixel width
    const int indicatorSize(position * (horizontal ? rect.width() : rect.height()));

    QRect indicatorRect;
    if (horizontal) {
        indicatorRect = QRect(rect.left() + (reverse ? rect.width() - indicatorSize : 0), rect.y(), indicatorSize, rect.height());
    } else {
        indicatorRect = QRect(rect.x(), reverse ? rect.top() : (rect.bottom() - indicatorSize + 1), rect.width(), indicatorSize);
    }

    return indicatorRect;
}

//___________________________________________________________________________________________________________________
QRect Style::frameContentsRect(const QStyleOption *option, const QWidget *widget) const
{

    if (!StyleConfigData::sidePanelDrawFrame() && qobject_cast<const QAbstractScrollArea *>(widget)
        && widget->property(PropertyNames::sidePanelView).toBool()) {
        return option->rect;
    } else {
        // base class implementation
        return ParentStyleClass::subElementRect(SE_FrameContents, option, widget);
    }
}

//___________________________________________________________________________________________________________________
QRect Style::progressBarLabelRect(const QStyleOption *option, const QWidget *) const
{
    // cast option and check
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return QRect();
    }

    // get flags and check
    const bool textVisible(progressBarOption->textVisible);
    const bool busy(progressBarOption->minimum == 0 && progressBarOption->maximum == 0);
    if (!textVisible || busy) {
        return QRect();
    }

    // get direction and check
    const bool horizontal(BigPrivate::isProgressBarHorizontal(progressBarOption));
    if (!horizontal) {
        return QRect();
    }

    int textWidth = qMax(option->fontMetrics.size(_mnemonics->textFlags(), progressBarOption->text).width(),
                         option->fontMetrics.size(_mnemonics->textFlags(), QStringLiteral("100%")).width());

    auto rect(insideMargin(option->rect, Metrics::Frame_FrameWidth, 0));
    rect.setLeft(rect.right() - textWidth + 1);
    rect = visualRect(option, rect);

    return rect;
}

//___________________________________________________________________________________________________________________
QRect Style::headerArrowRect(const QStyleOption *option, const QWidget *) const
{
    // cast option and check
    const auto headerOption(qstyleoption_cast<const QStyleOptionHeader *>(option));
    if (!headerOption) {
        return option->rect;
    }

    // check if arrow is necessary
    if (headerOption->sortIndicator == QStyleOptionHeader::None) {
        return QRect();
    }

    auto arrowRect(insideMargin(option->rect, Metrics::Header_MarginWidth));
    arrowRect.setLeft(arrowRect.right() - Metrics::Header_ArrowSize + 1);

    return visualRect(option, arrowRect);
}

//___________________________________________________________________________________________________________________
QRect Style::headerLabelRect(const QStyleOption *option, const QWidget *) const
{
    // cast option and check
    const auto headerOption(qstyleoption_cast<const QStyleOptionHeader *>(option));
    if (!headerOption) {
        return option->rect;
    }

    // check if arrow is necessary
    auto labelRect(insideMargin(option->rect, Metrics::Header_MarginWidth, 0));
    if (headerOption->sortIndicator == QStyleOptionHeader::None) {
        return labelRect;
    }

    labelRect.adjust(0, 0, -Metrics::Header_ArrowSize - Metrics::Header_ItemSpacing, 0);
    return visualRect(option, labelRect);
}

//____________________________________________________________________
QRect Style::tabBarTabLeftButtonRect(const QStyleOption *option, const QWidget *) const
{
    // cast option and check
    const auto tabOption(qstyleoption_cast<const QStyleOptionTab *>(option));
    if (!tabOption || tabOption->leftButtonSize.isEmpty()) {
        return QRect();
    }

    const auto rect(option->rect);
    const QSize size(tabOption->leftButtonSize);
    QRect buttonRect(QPoint(0, 0), size);

    // vertical positioning
    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        buttonRect.moveLeft(rect.left() + AdwaitaMetrics::TabPadding);
        buttonRect.moveTop(rect.top() + (rect.height() - buttonRect.height()) / 2);
        buttonRect = visualRect(option, buttonRect);
        break;

    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        buttonRect.moveTop(rect.top() + ((rect.height() - buttonRect.height()) / 2));
        buttonRect.moveLeft((rect.width() - buttonRect.width()) / 2);
        break;

    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        buttonRect.moveTop(rect.top() + ((rect.height() - buttonRect.height()) / 2));
        buttonRect.moveLeft((rect.width() - buttonRect.width()) / 2);
        break;

    default:
        break;
    }

    return buttonRect;
}

//____________________________________________________________________
QRect Style::tabBarTabRightButtonRect(const QStyleOption *option, const QWidget *) const
{
    // cast option and check
    const auto tabOption(qstyleoption_cast<const QStyleOptionTab *>(option));
    if (!tabOption || tabOption->rightButtonSize.isEmpty()) {
        return QRect();
    }

    const auto rect(option->rect);
    const auto size(tabOption->rightButtonSize);
    QRect buttonRect(QPoint(0, 0), size);

    // vertical positioning
    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        buttonRect.moveRight(rect.right() - AdwaitaMetrics::TabPadding);
        buttonRect.moveTop(rect.top() + (rect.height() - buttonRect.height()) / 2);
        buttonRect = visualRect(option, buttonRect);
        break;

    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        buttonRect.moveTop(rect.top() + AdwaitaMetrics::TabPadding);
        buttonRect.moveLeft((rect.width() - buttonRect.width()) / 2);
        break;

    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        buttonRect.moveBottom(rect.bottom() - AdwaitaMetrics::TabPadding);
        buttonRect.moveLeft((rect.width() - buttonRect.width()) / 2);
        break;

    default:
        break;
    }

    return buttonRect;
}

//____________________________________________________________________
QRect Style::tabWidgetTabBarRect(const QStyleOption *option, const QWidget *widget) const
{
    // cast option and check
    const auto tabOption = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
    if (!tabOption) {
        return ParentStyleClass::subElementRect(SE_TabWidgetTabBar, option, widget);
    }

    // do nothing if tabbar is hidden
    const QSize tabBarSize(tabOption->tabBarSize);

    auto rect(option->rect);
    QRect tabBarRect(QPoint(0, 0), tabBarSize);

    Qt::Alignment tabBarAlignment(styleHint(SH_TabBar_Alignment, option, widget));

    // horizontal positioning
    const bool verticalTabs(isVerticalTab(tabOption->shape));
    if (verticalTabs) {
        tabBarRect.setHeight(qMin(tabBarRect.height(), rect.height() - 2));
        if (tabBarAlignment == Qt::AlignCenter) {
            tabBarRect.moveTop(rect.top() + (rect.height() - tabBarRect.height()) / 2);
        } else {
            tabBarRect.moveTop(rect.top() + 1);
        }

    } else {
        // account for corner rects
        // need to re-run visualRect to remove right-to-left handling, since it is re-added on tabBarRect at the end
        const auto leftButtonRect(visualRect(option, subElementRect(SE_TabWidgetLeftCorner, option, widget)));
        const auto rightButtonRect(visualRect(option, subElementRect(SE_TabWidgetRightCorner, option, widget)));

        rect.setLeft(leftButtonRect.width());
        rect.setRight(rightButtonRect.left() - 1);

        tabBarRect.setWidth(qMin(tabBarRect.width(), rect.width() - 2));
        if (tabBarAlignment == Qt::AlignCenter) {
            tabBarRect.moveLeft(rect.left() + (rect.width() - tabBarRect.width()) / 2);
        } else {
            tabBarRect.moveLeft(rect.left() + 1);
        }

        tabBarRect = visualRect(option, tabBarRect);
    }

    // expand the tab bar towards the frame to cover the frame's border
    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        tabBarRect.moveTop(rect.top());
        tabBarRect.setBottom(tabBarRect.bottom() + 1);
        break;

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        tabBarRect.moveBottom(rect.bottom());
        tabBarRect.setTop(tabBarRect.top() - 1);
        break;

    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        tabBarRect.moveLeft(rect.left());
        tabBarRect.setRight(tabBarRect.right() + 1);
        break;

    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        tabBarRect.moveRight(rect.right());
        tabBarRect.setLeft(tabBarRect.left() - 1);
        break;

    default:
        break;
    }

    return tabBarRect;
}

//____________________________________________________________________
QRect Style::tabWidgetTabContentsRect(const QStyleOption *option, const QWidget *widget) const
{
    // cast option and check
    const auto tabOption = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
    if (!tabOption) {
        return option->rect;
    }

    // do nothing if tabbar is hidden
    if (tabOption->tabBarSize.isEmpty()) {
        return option->rect;
    }
    const auto rect = tabWidgetTabPaneRect(option, widget);

    const bool documentMode(tabOption->lineWidth == 0);
    if (documentMode) {
        // add margin only to the relevant side
        switch (tabOption->shape) {
        case QTabBar::RoundedNorth:
        case QTabBar::TriangularNorth:
            return rect.adjusted(0, Metrics::TabWidget_MarginWidth, 0, 0);

        case QTabBar::RoundedSouth:
        case QTabBar::TriangularSouth:
            return rect.adjusted(0, 0, 0, -Metrics::TabWidget_MarginWidth);

        case QTabBar::RoundedWest:
        case QTabBar::TriangularWest:
            return rect.adjusted(Metrics::TabWidget_MarginWidth, 0, 0, 0);

        case QTabBar::RoundedEast:
        case QTabBar::TriangularEast:
            return rect.adjusted(0, 0, -Metrics::TabWidget_MarginWidth, 0);

        default:
            return rect;
        }

    } else {
        return insideMargin(rect, BigPrivate::drawsTabCard(tabOption, widget) ? Metrics::TabWidget_FramedMarginWidth : Metrics::TabWidget_MarginWidth);
    }
}

//____________________________________________________________________
QRect Style::tabWidgetTabPaneRect(const QStyleOption *option, const QWidget *) const
{
    const auto tabOption = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
    if (!tabOption || tabOption->tabBarSize.isEmpty()) {
        return option->rect;
    }

    const int overlap = Metrics::TabBar_BaseOverlap - 1;
    const QSize tabBarSize(tabOption->tabBarSize - QSize(overlap, overlap));

    auto rect(option->rect);
    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        rect.adjust(0, tabBarSize.height(), 0, 0);
        break;

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        rect.adjust(0, 0, 0, -tabBarSize.height());
        break;

    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        rect.adjust(tabBarSize.width(), 0, 0, 0);
        break;

    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        rect.adjust(0, 0, -tabBarSize.width(), 0);
        break;

    default:
        return QRect();
    }

    return rect;
}

//____________________________________________________________________
QRect Style::tabWidgetCornerRect(SubElement element, const QStyleOption *option, const QWidget *) const
{
    // cast option and check
    const auto tabOption = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
    if (!tabOption) {
        return option->rect;
    }

    // do nothing if tabbar is hidden
    const QSize tabBarSize(tabOption->tabBarSize);
    if (tabBarSize.isEmpty()) {
        return QRect();
    }

    // do nothing for vertical tabs
    const bool verticalTabs(isVerticalTab(tabOption->shape));
    if (verticalTabs) {
        return QRect();
    }

    const auto rect(option->rect);
    QRect cornerRect;
    switch (element) {
    case SE_TabWidgetLeftCorner:
        cornerRect = QRect(QPoint(0, 0), tabOption->leftCornerWidgetSize);
        cornerRect.moveLeft(rect.left());
        break;

    case SE_TabWidgetRightCorner:
        cornerRect = QRect(QPoint(0, 0), tabOption->rightCornerWidgetSize);
        cornerRect.moveRight(rect.right());
        break;

    default:
        break;
    }

    // expend height to tabBarSize, if needed, to make sure base is properly rendered
    cornerRect.setHeight(qMax(cornerRect.height(), tabBarSize.height() + 1));

    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        cornerRect.moveTop(rect.top());
        break;

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        cornerRect.moveBottom(rect.bottom());
        break;

    default:
        break;
    }

    // return cornerRect;
    cornerRect = visualRect(option, cornerRect);
    return cornerRect;
}

//____________________________________________________________________
QRect Style::toolBoxTabContentsRect(const QStyleOption *option) const
{
    // cast option and check
    const auto toolBoxOption(qstyleoption_cast<const QStyleOptionToolBox *>(option));
    if (!toolBoxOption) {
        return option->rect;
    }

    // copy rect
    const auto &rect(option->rect);

    return insideMargin(rect, Metrics::ToolBox_TabMarginWidth);
}

//______________________________________________________________
QRect Style::groupBoxSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    QRect rect = option->rect;
    const auto groupBoxOption = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
    const bool isAdwaitaCard =
        groupBoxOption && !(groupBoxOption->features & QStyleOptionFrame::Flat) && !(groupBoxOption->subControls & QStyle::SC_GroupBoxCheckBox);
    if (isAdwaitaCard) {
        rect.adjust(1, 1, -1, -1);
    }
    switch (subControl) {
    case SC_GroupBoxFrame:
        return rect;

    case SC_GroupBoxContents: {
        // cast option and check
        if (!groupBoxOption) {
            break;
        }

        // take out frame width
        rect = insideMargin(rect, Metrics::Frame_FrameWidth);

        // get state
        const bool checkable(groupBoxOption->subControls & QStyle::SC_GroupBoxCheckBox);
        const bool emptyText(groupBoxOption->text.isEmpty());

        // calculate title height
        int titleHeight(0);
        if (!emptyText) {
            titleHeight = QFontMetrics(BigPrivate::groupBoxTitleFont(groupBoxOption, widget)).height();
        }
        if (checkable) {
            titleHeight = qMax(titleHeight, int(Metrics::CheckBox_Size));
        }

        // add margin
        if (titleHeight > 0) {
            titleHeight += 2 * Metrics::GroupBox_TitleMarginWidth;
        }

        rect.adjust(0, titleHeight, 0, 0);
        return rect;
    }

    case SC_GroupBoxCheckBox:
    case SC_GroupBoxLabel: {
        // cast option and check
        if (!groupBoxOption) {
            break;
        }

        // take out frame width
        rect = insideMargin(rect, Metrics::Frame_FrameWidth);

        const bool emptyText(groupBoxOption->text.isEmpty());
        const bool checkable(groupBoxOption->subControls & QStyle::SC_GroupBoxCheckBox);

        const QFontMetrics fontMetrics(BigPrivate::groupBoxTitleFont(groupBoxOption, widget));

        // calculate title height
        int titleHeight(0);
        int titleWidth(0);
        if (!emptyText) {
            titleHeight = qMax(titleHeight, fontMetrics.height());
            titleWidth += fontMetrics.size(_mnemonics->textFlags(), groupBoxOption->text).width();
        }

        if (checkable) {
            titleHeight = qMax(titleHeight, int(Metrics::CheckBox_Size));
            titleWidth += Metrics::CheckBox_Size;
            if (!emptyText) {
                titleWidth += Metrics::CheckBox_ItemSpacing;
            }
        }

        // adjust height
        auto titleRect(rect);
        titleRect.setHeight(titleHeight);
        titleRect.translate(0, Metrics::GroupBox_TitleMarginWidth);

        titleRect.setWidth(titleWidth);
        if (option->direction == Qt::LeftToRight) {
            titleRect.moveLeft(rect.left() + AdwaitaMetrics::MenuPadding);
        } else {
            titleRect.moveRight(rect.right() - AdwaitaMetrics::MenuPadding);
        }

        if (subControl == SC_GroupBoxCheckBox) {
            // vertical centering
            titleRect = centerRect(titleRect, titleWidth, Metrics::CheckBox_Size);

            // horizontal positioning
            const QRect subRect(titleRect.topLeft(), QSize(Metrics::CheckBox_Size, titleRect.height()));
            return visualRect(option->direction, titleRect, subRect);
        } else {
            // vertical centering
            titleRect = centerRect(titleRect, titleWidth, fontMetrics.height());

            // horizontal positioning
            auto subRect(titleRect);
            if (checkable) {
                subRect.adjust(Metrics::CheckBox_Size + Metrics::CheckBox_ItemSpacing, 0, 0, 0);
            }
            return visualRect(option->direction, titleRect, subRect);
        }
    }

    default:
        break;
    }

    return ParentStyleClass::subControlRect(CC_GroupBox, option, subControl, widget);
}

//___________________________________________________________________________________________________________________
QRect Style::toolButtonSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    // cast option and check
    const auto toolButtonOption = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (!toolButtonOption) {
        return ParentStyleClass::subControlRect(CC_ToolButton, option, subControl, widget);
    }

    const auto menuStyle = BigPrivate::toolButtonMenuArrowStyle(toolButtonOption);
    const bool isCompactToolBarButton = AdwaitaMetrics::isAdwaitaCompactMode() && widget && qobject_cast<const QToolBar *>(widget->parentWidget());
    const int inlineArrowEndPadding = isCompactToolBarButton ? AdwaitaMetrics::CompactToolButtonInlineArrowEndPadding : Metrics::Button_ItemSpacing;

    // store rect
    const auto &rect(option->rect);
    const int menuButtonWidth(Metrics::MenuButton_IndicatorWidth);
    switch (subControl) {
    case SC_ToolButtonMenu: {
        // check features
        if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::None) {
            return QRect();
        }

        auto menuRect(rect);
        if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineSmall) {
            menuRect.setRight(menuRect.right() - inlineArrowEndPadding);
            menuRect.setLeft(menuRect.right() - AdwaitaMetrics::ToolButtonInlineArrowSize + 1);
        } else {
            menuRect.setLeft(rect.right() - menuButtonWidth + 1);
        }

        return visualRect(option, menuRect);
    }

    case SC_ToolButton: {
        if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::SubControl) {
            auto contentsRect(rect);
            contentsRect.setRight(rect.right() - menuButtonWidth);
            return visualRect(option, contentsRect);
        } else if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineSmall) {
            auto contentsRect(rect);
            contentsRect.setRight(rect.right() - AdwaitaMetrics::ToolButtonInlineArrowSize - inlineArrowEndPadding);
            return visualRect(option, contentsRect);
        } else {
            return rect;
        }
    }

    default:
        return QRect();
    }
}

//___________________________________________________________________________________________________________________
QRect Style::comboBoxSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    // cast option and check
    const auto comboBoxOption(qstyleoption_cast<const QStyleOptionComboBox *>(option));
    if (!comboBoxOption) {
        return ParentStyleClass::subControlRect(CC_ComboBox, option, subControl, widget);
    }

    const bool editable(comboBoxOption->editable);
    const bool flat(editable && !comboBoxOption->frame);

    // copy rect
    auto rect(option->rect);

    switch (subControl) {
    case SC_ComboBoxFrame:
        return flat ? rect : QRect();
    case SC_ComboBoxListBoxPopup:
        return rect;

    case SC_ComboBoxArrow: {
        // take out frame width
        if (!flat) {
            rect = insideMargin(rect, Metrics::Frame_FrameWidth);
        }

        QRect arrowRect(rect.right() - Metrics::MenuButton_IndicatorWidth + 1, rect.top(), Metrics::MenuButton_IndicatorWidth, rect.height());

        arrowRect = centerRect(arrowRect, Metrics::MenuButton_IndicatorWidth, Metrics::MenuButton_IndicatorWidth);
        return visualRect(option, arrowRect);
    }

    case SC_ComboBoxEditField: {
        QRect labelRect;
        const int frameWidth(pixelMetric(PM_ComboBoxFrameWidth, option, widget));
        labelRect = QRect(rect.left(), rect.top(), rect.width() - Metrics::MenuButton_IndicatorWidth, rect.height());

        // remove margins
        if (!flat && rect.height() >= option->fontMetrics.height() + 2 * frameWidth) {
            labelRect.adjust(frameWidth, frameWidth, 0, -frameWidth);
        }

        return visualRect(option, labelRect);
    }

    default:
        break;
    }

    return ParentStyleClass::subControlRect(CC_ComboBox, option, subControl, widget);
}

//___________________________________________________________________________________________________________________
QRect Style::spinBoxSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    // cast option and check
    const auto spinBoxOption(qstyleoption_cast<const QStyleOptionSpinBox *>(option));
    if (!spinBoxOption) {
        return ParentStyleClass::subControlRect(CC_SpinBox, option, subControl, widget);
    }
    const bool flat(!spinBoxOption->frame);

    // copy rect
    auto rect(option->rect);

    switch (subControl) {
    case SC_SpinBoxFrame:
        return flat ? QRect() : rect;

    case SC_SpinBoxUp:
    case SC_SpinBoxDown: {
        const int extent = qMin(rect.height(), AdwaitaMetrics::SpinButtonExtent);
        const int trailingOffset = subControl == SC_SpinBoxUp ? 0 : extent;
        const QRect buttonRect(rect.right() - trailingOffset - extent + 1, rect.top(), extent, rect.height());
        return visualRect(option, buttonRect);
    }

    case SC_SpinBoxEditField: {
        const bool showButtons = spinBoxOption->buttonSymbols != QAbstractSpinBox::NoButtons;

        QRect labelRect = rect;
        if (showButtons) {
            const int buttonWidth = 2 * AdwaitaMetrics::SpinButtonExtent;
            labelRect.setRight(rect.right() - buttonWidth);
        }

        // remove right side line editor margins
        const int frameWidth(pixelMetric(PM_SpinBoxFrameWidth, option, widget));
        if (!flat && labelRect.height() >= option->fontMetrics.height() + 2 * frameWidth) {
            labelRect.adjust(frameWidth, frameWidth, showButtons ? 0 : -frameWidth, -frameWidth);
        }

        return visualRect(option, labelRect);
    }

    default:
        break;
    }

    return ParentStyleClass::subControlRect(CC_SpinBox, option, subControl, widget);
}

//___________________________________________________________________________________________________________________
QRect Style::scrollBarSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return ParentStyleClass::subControlRect(CC_ScrollBar, option, subControl, widget);
    }

    // get relevant state
    const State &state(option->state);
    const bool horizontal(state & State_Horizontal);

    switch (subControl) {
    case SC_ScrollBarSubLine:
    case SC_ScrollBarAddLine:
        return QRect();
    case SC_ScrollBarGroove: {
        QRect groove(option->rect);
        if (horizontal) {
            groove.adjust(AdwaitaMetrics::scrollBarSizes().endMargin, 0, -AdwaitaMetrics::scrollBarSizes().endMargin, 0);
        } else {
            groove.adjust(0, AdwaitaMetrics::scrollBarSizes().endMargin, 0, -AdwaitaMetrics::scrollBarSizes().endMargin);
        }
        return groove;
    }
    default:
        break;
    }

    switch (subControl) {
    case SC_ScrollBarSlider: {
        // handle RTL here to unreflect things if need be
        auto groove = visualRect(option, scrollBarSubControlRect(option, SC_ScrollBarGroove, widget));

        if (sliderOption->minimum == sliderOption->maximum) {
            return groove;
        }

        // Figure out how much room there is
        int space(horizontal ? groove.width() : groove.height());

        // Calculate the portion of this space that the slider should occupy
        int sliderSize = space * qreal(sliderOption->pageStep) / (sliderOption->maximum - sliderOption->minimum + sliderOption->pageStep);
        sliderSize = qMax(sliderSize, AdwaitaMetrics::scrollBarSizes().minSliderLength);
        sliderSize = qMin(sliderSize, space);

        space -= sliderSize;
        if (space <= 0) {
            return groove;
        }

        int pos = qRound(qreal(sliderOption->sliderPosition - sliderOption->minimum) / (sliderOption->maximum - sliderOption->minimum) * space);
        if (sliderOption->upsideDown)
            pos = space - pos;

        // return the slider rect, accounting for any enlargement of slider at extremities
        if (horizontal) {
            return visualRect(option, QRect(groove.left() + pos, groove.top(), sliderSize, groove.height()));
        } else {
            return visualRect(option, QRect(groove.left(), groove.top() + pos, groove.width(), sliderSize));
        }
    }

    case SC_ScrollBarSubPage: {
        // handle RTL here to unreflect things if need be
        auto slider = visualRect(option, subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget));
        auto groove = visualRect(option, subControlRect(CC_ScrollBar, option, SC_ScrollBarGroove, widget));

        if (horizontal) {
            return visualRect(option, QRect(groove.left(), groove.top(), slider.left() - groove.left(), groove.height()));
        } else {
            return visualRect(option, QRect(groove.left(), groove.top(), groove.width(), slider.top() - groove.top()));
        }
    }

    case SC_ScrollBarAddPage: {
        // handle RTL here to unreflect things if need be
        auto slider = visualRect(option, subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget));
        auto groove = visualRect(option, subControlRect(CC_ScrollBar, option, SC_ScrollBarGroove, widget));

        if (horizontal)
            return visualRect(option, QRect(slider.right() + 1, groove.top(), groove.right() - slider.right(), groove.height()));
        else
            return visualRect(option, QRect(groove.left(), slider.bottom() + 1, groove.width(), groove.bottom() - slider.bottom()));
    }

    default:
        return ParentStyleClass::subControlRect(CC_ScrollBar, option, subControl, widget);
    }
}

//___________________________________________________________________________________________________________________
QRect Style::dialSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return ParentStyleClass::subControlRect(CC_Dial, option, subControl, widget);
    }

    // adjust rect to be square, and centered
    auto rect(option->rect);
    const int dimension(qMin(rect.width(), rect.height()));
    rect = centerRect(rect, dimension, dimension);

    switch (subControl) {
    case QStyle::SC_DialGroove:
        return insideMargin(rect, (Metrics::Slider_ControlThickness - AdwaitaMetrics::SliderGrooveThickness) / 2);
    case QStyle::SC_DialHandle: {
        // calculate angle at which handle needs to be drawn
        const qreal angle(dialAngle(sliderOption, sliderOption->sliderPosition));

        // groove rect
        const QRectF grooveRect(insideMargin(rect, Metrics::Slider_ControlThickness / 2));
        qreal radius(grooveRect.width() / 2);

        // slider center
        QPointF center(grooveRect.center() + QPointF(radius * std::cos(angle), -radius * std::sin(angle)));

        // slider rect
        QRect handleRect(0, 0, Metrics::Slider_ControlThickness, Metrics::Slider_ControlThickness);
        handleRect.moveCenter(center.toPoint());
        return handleRect;
    }

    default:
        return ParentStyleClass::subControlRect(CC_Dial, option, subControl, widget);
    }
}

//___________________________________________________________________________________________________________________
QRect Style::sliderSubControlRect(const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return ParentStyleClass::subControlRect(CC_Slider, option, subControl, widget);
    }

    // direction
    const bool horizontal(sliderOption->orientation == Qt::Horizontal);

    // somewhat a copy-pasta of QCommonStyle::subControlRect, except we want
    // to account for our specific tick marks, and perform centering.
    auto rect(sliderRectWithoutTickMarks(sliderOption));

    switch (subControl) {
    case SC_SliderHandle: {
        QRect ret(centerRect(rect, Metrics::Slider_ControlThickness, Metrics::Slider_ControlThickness));
        constexpr int len = Metrics::Slider_ControlThickness;
        const int sliderPos = sliderPositionFromValue(sliderOption->minimum,
                                                      sliderOption->maximum,
                                                      sliderOption->sliderPosition,
                                                      (horizontal ? rect.width() : rect.height()) - len,
                                                      sliderOption->upsideDown);
        if (horizontal) {
            ret.moveLeft(rect.x() + sliderPos);
        } else {
            ret.moveTop(rect.y() + sliderPos);
        }
        ret = visualRect(option->direction, rect, ret);
        return ret;
    }

    case SC_SliderGroove: {
        auto grooveRect = insideMargin(rect, pixelMetric(PM_DefaultFrameWidth, option, widget));
        const int grooveThickness = AdwaitaMetrics::SliderGrooveThickness;

        // centering
        if (horizontal) {
            grooveRect = centerRect(rect, grooveRect.width(), grooveThickness);
        } else {
            grooveRect = centerRect(rect, grooveThickness, grooveRect.height());
        }
        return grooveRect;
    }

    default:
        return ParentStyleClass::subControlRect(CC_Slider, option, subControl, widget);
    }
}

//______________________________________________________________
QSize Style::checkBoxSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *) const
{
    // get contents size
    QSize size(contentsSize);

    // add focus height
    size = expandSize(size, 0, Metrics::CheckBox_FocusMarginWidth);

    // make sure there is enough height for indicator
    size.setHeight(qMax(size.height(), int(Metrics::CheckBox_Size)));

    // Add space for the indicator
    size.rwidth() += Metrics::CheckBox_Size;

    auto buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (!buttonOption) {
        return size;
    }

    if (!buttonOption->icon.isNull()) {
        // Add space for the icon
        size.rwidth() += Metrics::CheckBox_ItemSpacing;
    }

    if (!buttonOption->text.isEmpty()) {
        // also add extra space, to leave room to the right of the label
        size.rwidth() += Metrics::CheckBox_ItemSpacing;
    }

    return size;
}

//______________________________________________________________
QSize Style::lineEditSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto frameOption(qstyleoption_cast<const QStyleOptionFrame *>(option));
    if (!frameOption) {
        return contentsSize;
    }

    const bool flat(frameOption->lineWidth == 0);
    QSize size = flat ? contentsSize : expandSize(contentsSize, Metrics::LineEdit_FrameWidth);
    if (!flat) {
        size.setHeight(qMax(size.height(), AdwaitaMetrics::ControlHeight));
    }
    return size;
}

//______________________________________________________________
QSize Style::comboBoxSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto comboBoxOption(qstyleoption_cast<const QStyleOptionComboBox *>(option));
    if (!comboBoxOption) {
        return contentsSize;
    }

    // copy size
    QSize size(contentsSize);

    // make sure there is enough height for the button
    size.setHeight(qMax(size.height(), int(Metrics::MenuButton_IndicatorWidth)));

    // add relevant margin
    const int frameWidth(pixelMetric(PM_ComboBoxFrameWidth, option, widget));
    size = expandSize(size, frameWidth);

    // add button width and spacing
    size.rwidth() += Metrics::MenuButton_IndicatorWidth + 2;
    size.rwidth() += Metrics::Button_ItemSpacing;

    const bool buttonFace = comboBoxOption->frame && !comboBoxOption->editable;
    if (AdwaitaMetrics::raisedRoom()) {
        size.setHeight(qMax(size.height(), AdwaitaMetrics::ControlHeight));
        size += AdwaitaMetrics::depthRoomGrowth(buttonFace);
    } else {
        // A button face is inset by the shadow's room (Renderer::shadowedRect):
        // the combo grows by it to stand as tall as an entry beside it.
        const int faceRoom = buttonFace ? 2 * qRound(PenWidth::Shadow) : 0;
        size.setHeight(qMax(size.height(), AdwaitaMetrics::ControlHeight + faceRoom));
    }
    return size;
}

//______________________________________________________________
QSize Style::spinBoxSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto spinBoxOption(qstyleoption_cast<const QStyleOptionSpinBox *>(option));
    if (!spinBoxOption) {
        return contentsSize;
    }

    const bool flat(!spinBoxOption->frame);

    // copy size
    QSize size(contentsSize);

    // add editor margins
    const int frameWidth(pixelMetric(PM_SpinBoxFrameWidth, option, widget));
    if (!flat) {
        size = expandSize(size, frameWidth);
    }

    // make sure there is enough height for the button
    size.setHeight(qMax(size.height(), int(Metrics::SpinBox_ArrowButtonWidth)));

    // add button width and spacing
    const bool showButtons = spinBoxOption->buttonSymbols != QAbstractSpinBox::NoButtons;
    if (showButtons) {
        size.rwidth() += 2 * AdwaitaMetrics::SpinButtonExtent;
    }

    size.setHeight(qMax(size.height(), AdwaitaMetrics::ControlHeight));
    return size;
}

int Style::sliderTickMarksLength()
{
    const bool disableTicks(!StyleConfigData::sliderDrawTickMarks());
    const int grooveThickness = AdwaitaMetrics::SliderGrooveThickness;

    /*
     * Qt adds its own tick length directly inside QSlider.
     * Take it out and replace by ours, if needed
     */
    const int tickLength(
        disableTicks ? 0 : (Metrics::Slider_TickLength + Metrics::Slider_TickMarginWidth + (grooveThickness - Metrics::Slider_ControlThickness) / 2));
    constexpr int builtInTickLength(5);
    return tickLength - builtInTickLength;
}

QRect Style::sliderRectWithoutTickMarks(const QStyleOptionSlider *option)
{
    // store tick position and orientation
    const QSlider::TickPosition tickPosition(option->tickPosition);
    const bool horizontal(option->orientation == Qt::Horizontal);
    const int tick = sliderTickMarksLength();

    auto rect(option->rect);

    if (horizontal) {
        if (tickPosition & QSlider::TicksAbove) {
            rect.setTop(-tick);
        }
        if (tickPosition & QSlider::TicksBelow) {
            rect.setBottom(rect.bottom() + tick);
        }
    } else {
        if (tickPosition & QSlider::TicksAbove) {
            rect.setLeft(-tick);
        }
        if (tickPosition & QSlider::TicksBelow) {
            rect.setRight(rect.right() + tick);
        }
    }

    return rect;
}

//______________________________________________________________
QSize Style::sliderSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return contentsSize;
    }

    // store tick position and orientation
    const QSlider::TickPosition tickPosition(sliderOption->tickPosition);
    const bool horizontal(sliderOption->orientation == Qt::Horizontal);
    const int tick = sliderTickMarksLength();

    // do nothing if no ticks are requested
    if (tickPosition == QSlider::NoTicks) {
        return contentsSize;
    }

    QSize size(contentsSize);
    if (horizontal) {
        if (tickPosition & QSlider::TicksAbove) {
            size.rheight() += tick;
        }
        if (tickPosition & QSlider::TicksBelow) {
            size.rheight() += tick;
        }
    } else {
        if (tickPosition & QSlider::TicksAbove) {
            size.rwidth() += tick;
        }
        if (tickPosition & QSlider::TicksBelow) {
            size.rwidth() += tick;
        }
    }

    return size;
}

//______________________________________________________________
QSize Style::pushButtonSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto buttonOption(qstyleoption_cast<const QStyleOptionButton *>(option));
    if (!buttonOption) {
        return contentsSize;
    }

    // output
    QSize size;

    // check text and icon
    const bool hasText(!buttonOption->text.isEmpty());
    bool hasIcon(!buttonOption->icon.isNull());

    if (!(hasText || hasIcon)) {
        /*
        no text nor icon is passed.
        assume custom button and use contentsSize as a starting point
        */
        size = contentsSize;

    } else {
        /*
        rather than trying to guess what Qt puts into its contents size calculation,
        we recompute the button size entirely, based on button option
        this ensures consistency with the rendering stage
        */

        // update has icon to honour showIconsOnPushButtons, when possible
        hasIcon &= (showIconsOnPushButtons() || !hasText);

        // text
        if (hasText) {
            const int textFlags(_mnemonics->textFlags() | Qt::AlignCenter);
            size = option->fontMetrics.size(textFlags, buttonOption->text);
        }

        // icon
        if (hasIcon) {
            QSize iconSize = buttonOption->iconSize;
            if (!iconSize.isValid()) {
                iconSize = QSize(pixelMetric(PM_SmallIconSize, option, widget), pixelMetric(PM_SmallIconSize, option, widget));
            }

            size.setHeight(qMax(size.height(), iconSize.height()));
            size.rwidth() += iconSize.width();

            if (hasText) {
                size.rwidth() += Metrics::Button_ItemSpacing;
            }
        }
    }

    // menu
    const bool hasMenu(buttonOption->features & QStyleOptionButton::HasMenu);
    if (hasMenu) {
        size.rwidth() += Metrics::MenuButton_IndicatorWidth;
        if (hasText || hasIcon) {
            size.rwidth() += Metrics::Button_ItemSpacing;
        }
    }

    // expand with buttons margin
    size = expandSize(size, Metrics::Button_MarginWidth);

    // make sure buttons have a minimum width
    if (hasText) {
        size.setWidth(qMax(size.width(), int(Metrics::Button_MinWidth)));
    }

    // finally add frame margins
    size = expandSize(size, Metrics::Frame_FrameWidth);
    const int minimumHeight = AdwaitaMetrics::raisedRoom() ? AdwaitaMetrics::DepthButtonHeight : AdwaitaMetrics::ControlHeight;
    size.setHeight(qMax(size.height(), minimumHeight));
    if (AdwaitaMetrics::raisedRoom()) {
        size += AdwaitaMetrics::depthRoomGrowth(!(buttonOption->features & QStyleOptionButton::Flat));
    }
    return size;
}

//______________________________________________________________
QSize Style::toolButtonSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto toolButtonOption = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (!toolButtonOption) {
        return contentsSize;
    }

    // copy size
    QSize size = contentsSize;

    // get relevant state flags
    const State &state(option->state);
    const bool autoRaise(state & State_AutoRaise);

    const auto menuStyle = BigPrivate::toolButtonMenuArrowStyle(toolButtonOption);
    if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineLarge) {
        size.rwidth() += Metrics::MenuButton_IndicatorWidth;
    }

    const bool isDolphinStatusBarSpaceButton = BigPrivate::isDolphinStatusBarSpaceButton(widget);
    const bool isCompactToolBarButton = AdwaitaMetrics::isAdwaitaCompactMode() && widget && qobject_cast<const QToolBar *>(widget->parentWidget());
    const int marginWidth(autoRaise ? Metrics::ToolButton_MarginWidth : Metrics::Button_MarginWidth + Metrics::Frame_FrameWidth);
    const int marginHeight = isCompactToolBarButton ? AdwaitaMetrics::CompactToolBarMargin : marginWidth;

    size = expandSize(size, marginWidth, marginHeight);

    if (!isDolphinStatusBarSpaceButton) {
        const int extent = isCompactToolBarButton ? AdwaitaMetrics::CompactToolButtonExtent
            : AdwaitaMetrics::raisedRoom()        ? AdwaitaMetrics::DepthButtonHeight
                                                  : AdwaitaMetrics::ToolButtonExtent;
        size.setHeight(qMax(size.height(), extent));
        if (toolButtonOption->toolButtonStyle == Qt::ToolButtonIconOnly) {
            size.setWidth(qMax(size.width(), extent));
        }
    }
    if (AdwaitaMetrics::raisedRoom()) {
        size += AdwaitaMetrics::depthRoomGrowth(!autoRaise);
    }

    return size;
}

//______________________________________________________________
QSize Style::menuBarItemSizeFromContents(const QStyleOption *, const QSize &contentsSize, const QWidget *) const
{
    if (AdwaitaMetrics::isAdwaitaCompactMode()) {
        auto size = expandSize(contentsSize, Metrics::MenuBarItem_MarginWidth, 0);
        size.rheight() += AdwaitaMetrics::CompactMenuBarItemVerticalPadding;
        return size;
    }

    return expandSize(contentsSize, Metrics::MenuBarItem_MarginWidth, Metrics::MenuBarItem_MarginHeight);
}

//______________________________________________________________
QSize Style::menuItemSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (!menuItemOption) {
        return contentsSize;
    }

    /*
     * First calculate the intrinsic size of the item.
     * this must be kept consistent with what's in drawMenuItemControl
     */
    switch (menuItemOption->menuItemType) {
    case QStyleOptionMenuItem::Normal:
    case QStyleOptionMenuItem::DefaultItem:
    case QStyleOptionMenuItem::SubMenu: {
        QString text = menuItemOption->text;
        qsizetype acceleratorSeparatorPos = text.indexOf(QLatin1Char('\t'));
        const bool hasAccelerator = acceleratorSeparatorPos >= 0;
        if (hasAccelerator) {
            text = text.left(acceleratorSeparatorPos);
        }

        QFontMetrics fm(menuItemOption->font);
        QSize size = fm.boundingRect({}, Qt::TextHideMnemonic, text).size();

        int iconWidth = 0;
        if (showIconsInMenuItems()) {
            iconWidth =
                isQtQuickControl(option) ? qMax(pixelMetric(PM_SmallIconSize, option, widget), menuItemOption->maxIconWidth) : menuItemOption->maxIconWidth;
        }

        int leftColumnWidth = 0;

        const int indicatorWidth = menuItemOption->menuHasCheckableItems ? AdwaitaMetrics::MenuIndicatorSize : 0;
        if (iconWidth > 0 || indicatorWidth > 0) {
            leftColumnWidth += qMax(iconWidth, indicatorWidth) + Metrics::MenuItem_ItemSpacing;
        }

        // add spacing for accelerator
        /*
         * Note:
         * The width of the accelerator itself is not included here since
         * Qt will add that on separately after obtaining the
         * sizeFromContents() for each menu item in the menu to be shown
         * ( see QMenuPrivate::calcActionRects() )
         */
        if (hasAccelerator) {
            size.rwidth() += AdwaitaMetrics::MenuAcceleratorSpacing;
        }

        // right column
        const int rightColumnWidth =
            menuItemOption->menuItemType == QStyleOptionMenuItem::SubMenu ? AdwaitaMetrics::MenuArrowSize + Metrics::MenuItem_ItemSpacing : 0;
        size.rwidth() += leftColumnWidth + rightColumnWidth;

        // make sure height is large enough for icon and arrow
        size.setHeight(qMax(size.height(), AdwaitaMetrics::MenuArrowSize));
        size.setHeight(qMax(size.height(), AdwaitaMetrics::MenuIndicatorSize));
        size.setHeight(qMax(size.height(), iconWidth));
        const int horizontalPadding = AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuPadding : AdwaitaMetrics::MenuPadding;
        size = expandSize(size, horizontalPadding, Metrics::MenuItem_MarginHeight);
        const int horizontalMargin = pixelMetric(PM_MenuHMargin, option, widget);
        size.setWidth(qMax(size.width(), AdwaitaMetrics::PopoverMinimumWidth - 2 * horizontalMargin));
        const int minimumHeight = AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuItemHeight : AdwaitaMetrics::MenuItemHeight;
        size.setHeight(qMax(size.height(), minimumHeight));
        return size;
    }

    case QStyleOptionMenuItem::Separator: {
        // contentsSize for separators in QMenuPrivate::updateActionRects() is {2,2}
        // We choose to override that.
        // Have at least 1px for separator line.
        int w = 1;
        int h = 1;

        // If the menu item is a section, add width for text
        // and make height the same as other menu items, plus extra top padding.
        if (!menuItemOption->text.isEmpty()) {
            const auto font = withWeight(menuItemOption->font, QFont::Bold);
            QFontMetrics fm(font);
            QRect textRect = fm.boundingRect({}, Qt::TextSingleLine | Qt::TextHideMnemonic, menuItemOption->text);
            w = qMax(w, textRect.width());
            h = qMax(h, fm.height());

            if (showIconsInMenuItems()) {
                int iconWidth = menuItemOption->maxIconWidth;
                if (isQtQuickControl(option)) {
                    iconWidth = qMax(pixelMetric(PM_SmallIconSize, option, widget), iconWidth);
                }
                h = qMax(h, iconWidth);
            }

            if (menuItemOption->menuHasCheckableItems) {
                h = qMax(h, Metrics::CheckBox_Size);
            }

            h = qMax(h, Metrics::MenuButton_IndicatorWidth);
            h += Metrics::MenuItem_MarginHeight; // extra top padding
        }

        const int separatorHeight = AdwaitaMetrics::isAdwaitaCompactMode() && menuItemOption->text.isEmpty() ? AdwaitaMetrics::CompactMenuSeparatorHeight
                                                                                                             : h + Metrics::MenuItem_MarginHeight * 2;
        return {w + Metrics::MenuItem_MarginWidth * 2, separatorHeight};
    }

    // for all other cases, return input
    default:
        return contentsSize;
    }
}

//______________________________________________________________
QSize Style::progressBarSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *) const
{
    // cast option
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return contentsSize;
    }

    const bool horizontal(BigPrivate::isProgressBarHorizontal(progressBarOption));

    // make local copy
    QSize size(contentsSize);

    if (horizontal) {
        // check text visibility
        const bool textVisible(progressBarOption->textVisible);

        size.setWidth(qMax(size.width(), int(Metrics::ProgressBar_Thickness)));
        size.setHeight(qMax(size.height(), int(Metrics::ProgressBar_Thickness)));
        if (textVisible) {
            size.setHeight(qMax(size.height(), option->fontMetrics.height()));
        }

    } else {
        size.setHeight(qMax(size.height(), int(Metrics::ProgressBar_Thickness)));
        size.setWidth(qMax(size.width(), int(Metrics::ProgressBar_Thickness)));
    }

    return size;
}

//______________________________________________________________
QSize Style::tabWidgetSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // cast option and check
    const auto tabOption = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
    if (!tabOption) {
        return expandSize(contentsSize, Metrics::TabWidget_MarginWidth);
    }
    const int margin = BigPrivate::drawsTabCard(tabOption, widget) ? Metrics::TabWidget_FramedMarginWidth : Metrics::TabWidget_MarginWidth;

    // try to find direct children of type QTabBar and QStackedWidget
    // this is needed in order to add TabWidget margins only if they are necessary around tabWidget content, not the tabbar
    if (!widget) {
        return expandSize(contentsSize, margin);
    }
    QTabBar *tabBar = nullptr;
    QStackedWidget *stack = nullptr;
    const auto children(widget->children());
    for (auto child : children) {
        if (!tabBar) {
            tabBar = qobject_cast<QTabBar *>(child);
        }
        if (!stack) {
            stack = qobject_cast<QStackedWidget *>(child);
        }
        if (tabBar && stack) {
            break;
        }
    }

    if (!(tabBar && stack)) {
        return expandSize(contentsSize, margin);
    }

    // tab orientation
    const bool verticalTabs(tabOption && isVerticalTab(tabOption->shape));
    if (verticalTabs) {
        const int tabBarHeight = tabBar->minimumSizeHint().height();
        const int stackHeight = stack->minimumSizeHint().height();
        if (contentsSize.height() == tabBarHeight && tabBarHeight + 2 * (Metrics::Frame_FrameWidth - 1) >= stackHeight + 2 * margin) {
            return QSize(contentsSize.width() + 2 * margin, contentsSize.height() + 2 * (Metrics::Frame_FrameWidth - 1));
        } else {
            return expandSize(contentsSize, margin);
        }

    } else {
        const int tabBarWidth = tabBar->minimumSizeHint().width();
        const int stackWidth = stack->minimumSizeHint().width();
        if (contentsSize.width() == tabBarWidth && tabBarWidth + 2 * (Metrics::Frame_FrameWidth - 1) >= stackWidth + 2 * margin) {
            return QSize(contentsSize.width() + 2 * (Metrics::Frame_FrameWidth - 1), contentsSize.height() + 2 * margin);
        } else {
            return expandSize(contentsSize, margin);
        }
    }
}

//______________________________________________________________
QSize Style::tabBarTabSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *) const
{
    const auto tabOption(qstyleoption_cast<const QStyleOptionTab *>(option));
    const bool hasText(tabOption && !tabOption->text.isEmpty());
    const bool hasIcon(tabOption && !tabOption->icon.isNull());

    // calculate width increment for horizontal tabs
    int widthIncrement = 0;
    // QTabBar already reserves each side widget plus 4 px. That matches
    // AdwTab's title-to-close spacing, so the legacy item gap would reserve
    // the close-button area twice. Qt's 4 px icon gap only needs 2 px more
    // to match AdwTab's 6 px icon/title composition.
    widthIncrement = hasText && hasIcon ? AdwaitaMetrics::TabIconTextSpacing : 0;

    // add margins
    QSize size(contentsSize);

    // compare to minimum size
    const bool verticalTabs(tabOption && isVerticalTab(tabOption));
    if (verticalTabs) {
        size.rheight() += widthIncrement;
        if (hasIcon && !hasText) {
            size = size.expandedTo(QSize(Metrics::TabBar_TabMinHeight, 0));
        } else {
            size = size.expandedTo(QSize(Metrics::TabBar_TabMinHeight, Metrics::TabBar_TabMinWidth));
        }

    } else {
        size.rwidth() += widthIncrement;
        if (hasIcon && !hasText) {
            size = size.expandedTo(QSize(0, Metrics::TabBar_TabMinHeight));
        } else {
            size = size.expandedTo(QSize(Metrics::TabBar_TabMinWidth, Metrics::TabBar_TabMinHeight));
        }
    }

    if (verticalTabs) {
        size.setWidth(qMax(size.width(), AdwaitaMetrics::TabHeight));
    } else {
        size.setHeight(qMax(size.height(), AdwaitaMetrics::TabHeight));
    }

    return size;
}

//______________________________________________________________
QSize Style::headerSectionSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *) const
{
    // cast option and check
    const auto headerOption(qstyleoption_cast<const QStyleOptionHeader *>(option));
    if (!headerOption) {
        return contentsSize;
    }

    // get text size
    const bool horizontal(headerOption->orientation == Qt::Horizontal);
    const bool hasText(!headerOption->text.isEmpty());
    const bool hasIcon(!headerOption->icon.isNull());

    const QSize textSize(hasText ? headerOption->fontMetrics.size(0, headerOption->text) : QSize());
    const QSize iconSize(hasIcon ? QSize(22, 22) : QSize());

    // contents width
    int contentsWidth(0);
    if (hasText) {
        contentsWidth += textSize.width();
    }
    if (hasIcon) {
        contentsWidth += iconSize.width();
        if (hasText) {
            contentsWidth += Metrics::Header_ItemSpacing;
        }
    }

    // contents height
    int contentsHeight(hasText ? textSize.height() : headerOption->fontMetrics.height());
    if (hasIcon) {
        contentsHeight = qMax(contentsHeight, iconSize.height());
    }

    if (horizontal && headerOption->sortIndicator != QStyleOptionHeader::None) {
        // also add space for sort indicator
        contentsWidth += Metrics::Header_ArrowSize + Metrics::Header_ItemSpacing;
        contentsHeight = qMax(contentsHeight, int(Metrics::Header_ArrowSize));
    }

    // update contents size, add margins and return
    const QSize size(contentsSize.expandedTo(QSize(contentsWidth, contentsHeight)));
    return expandSize(size, Metrics::Header_MarginWidth);
}

//______________________________________________________________
QSize Style::itemViewItemSizeFromContents(const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    // call base class
    QSize size(ParentStyleClass::sizeFromContents(CT_ItemViewItem, option, contentsSize, widget));
    // Adwaita sizes its rows from the minimum height below, not from
    // Breeze's per-side item margins.
    size = expandSize(size, Metrics::ItemView_ItemMarginLeft + Metrics::ItemView_ItemMarginRight);
    const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    const bool isNavigationSidebar = BigPrivate::isNavigationSidebarItem(widget, viewItemOption);
    const int minimumHeight = isNavigationSidebar && AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactNavigationSidebarItemHeight
        : isNavigationSidebar                                                               ? AdwaitaMetrics::NavigationSidebarItemHeight
                                                                                            : AdwaitaMetrics::ItemViewHeight;
    size.setHeight(qMax(size.height(), minimumHeight));
    return size;
}

//______________________________________________________________
bool Style::drawFramePrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // copy palette and rect
    const auto &palette(option->palette);
    const auto &rect(option->rect);

    // copy state
    const State &state(option->state);
    if (!(state & (State_Sunken | State_Raised))) {
        return true;
    }

    const bool isInputWidget((widget && widget->testAttribute(Qt::WA_Hover))
                             || (isQtQuickControl(option) && option->styleObject->property("elementType").toString() == QStringLiteral("edit")));
    const bool isAdwaitaItemView = qobject_cast<const QAbstractItemView *>(widget);

    const bool enabled(state & State_Enabled);
    const bool mouseOver(enabled && isInputWidget && !isAdwaitaItemView && (state & State_MouseOver));
    const bool hasFocus(enabled && isInputWidget && !isAdwaitaItemView && (state & State_HasFocus));

    // focus takes precedence over mouse over
    _animations->inputWidgetEngine().updateState(widget, AnimationFocus, hasFocus);
    _animations->inputWidgetEngine().updateState(widget, AnimationHover, mouseOver && !hasFocus);

    // retrieve animation mode and opacity
    const AnimationMode mode(_animations->inputWidgetEngine().frameAnimationMode(widget));
    const qreal opacity(_animations->inputWidgetEngine().frameOpacity(widget));

    if (widget && widget->property(PropertyNames::bordersSides).isValid()) {
        const auto background(palette.base().color());
        const auto outline(_renderer->frameOutlineColor(palette));
        _renderer->renderFrameWithSides(painter, rect, background, widget->property(PropertyNames::bordersSides).value<Qt::Edges>(), outline);

        return true;
    }

    // render
    const bool isSidePanel = widget
        && (widget->property(PropertyNames::sidePanelView).toBool() || widget->inherits("KDEPrivate::KPageListView")
            || widget->inherits("KDEPrivate::KPageTreeView") || (widget->inherits("KFilePlacesView")));
    if (isSidePanel) {
        const auto outline = KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), AdwaitaMetrics::SplitterSeparatorAlpha);
        const bool reverseLayout(option->direction == Qt::RightToLeft);
        const Side side(reverseLayout ? SideRight : SideLeft);
        _renderer->renderSidePanelFrame(painter, rect, outline, side);

    } else {
        if (_frameShadowFactory->isRegistered(widget)) {
            // update frame shadow factory
            _frameShadowFactory->updateShadowsGeometry(widget, rect);
            _frameShadowFactory->updateState(widget, hasFocus, mouseOver, opacity, mode);
        }

        const auto background(palette.base().color());
        const auto outline(_renderer->frameOutlineColor(palette, mouseOver, hasFocus, opacity, mode));
        _renderer->renderFrame(painter, rect, background, outline);
    }

    return true;
}

//______________________________________________________________
bool Style::drawFrameLineEditPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // copy palette and rect
    const auto &palette(option->palette);
    const auto &rect(option->rect);

    // make sure there is enough room to render frame
    // copy state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool mouseOver(enabled && (state & State_MouseOver));
    const bool hasFocus(enabled && (state & State_HasFocus));

    const bool isQuickControl = isQtQuickControl(option);
    const QObject *animationTarget = isQuickControl ? option->styleObject : static_cast<const QObject *>(widget);

    // focus takes precedence over mouse over
    _animations->inputWidgetEngine().updateState(animationTarget, AnimationFocus, hasFocus);
    _animations->inputWidgetEngine().updateState(animationTarget, AnimationHover, mouseOver && !hasFocus);

    // retrieve animation mode and opacity
    const AnimationMode mode(_animations->inputWidgetEngine().frameAnimationMode(animationTarget));
    const qreal opacity(_animations->inputWidgetEngine().frameOpacity(animationTarget));

    // render
    // An inactive window's field lies on its plane's inactive tone, which the
    // tools area takes from the title bar, in that state's text.
    const auto group = palette.currentColorGroup() == QPalette::Inactive ? QPalette::Inactive : QPalette::Active;
    // Kirigami SearchField deliberately uses the View color set, whose
    // white surface makes a subtle entry overlay disappear against KCM
    // chrome. Adwaita entries are composed over the window surface.
    const auto surface =
        isQuickControl ? QApplication::palette().color(QPalette::Active, QPalette::Window) : BigPrivate::widgetSurfaceColor(palette, widget, group);
    const auto background = BigPrivate::entryFill(surface, palette.color(group, QPalette::Text));
    const qreal focusProgress = mode == AnimationFocus && opacity != AnimationData::OpacityInvalid ? qBound(0.0, opacity, 1.0) : (hasFocus ? 1.0 : 0.0);
    QPen outline(Qt::NoPen);
    if (focusProgress > 0) {
        outline = QPen(_renderer->alphaColor(_renderer->focusColor(palette), focusProgress), AdwaitaMetrics::FocusOutlineWidth);
    } else if (AdwaitaMetrics::highContrast()) {
        outline = QPen(KColorUtils::mix(surface, palette.color(group, QPalette::Text), AdwaitaMetrics::highContrastEdge()), PenWidth::Frame);
    } else if (AdwaitaMetrics::entryEdge() > 0) {
        outline = QPen(KColorUtils::mix(surface, palette.color(group, QPalette::Text), AdwaitaMetrics::entryEdge()), PenWidth::Frame);
    }
    _renderer->renderEntryFrame(painter, QRectF(rect), surface, background, outline, enabled);
    return true;
}

//___________________________________________________________________________________
bool Style::drawFrameFocusRectPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // no focus indicator on buttons / scrollbars, since it is rendered elsewhere
    if (qobject_cast<const QAbstractButton *>(widget) || qobject_cast<const QScrollBar *>(widget) || qobject_cast<const QGroupBox *>(widget)) {
        return true;
    }

    if (qobject_cast<const QTabBar *>(widget)) {
        return true;
    }

    // no focus indicator on ComboBox list items
    if (widget && widget->inherits("QComboBoxListView")) {
        return true;
    }

    if (option->styleObject && option->styleObject->property("elementType") == QLatin1String("button")) {
        return true;
    }

    const State &state(option->state);
    if (!(state & State_HasFocus)) {
        return true;
    }

    const auto itemView = qobject_cast<const QAbstractItemView *>(widget ? widget : option->styleObject);
    // Dolphin's item views are graphics widgets, and select several rows.
    if (itemView || qobject_cast<const QGraphicsWidget *>(option->styleObject)) {
        // As GTK's focus-visible, the current row rings while the keyboard drives
        // the view, selected or not; a click shows only the selection. Qt's flag
        // for this survives clicks, and Dolphin's views never set it.
        if (!_keyboardNavigation) {
            return true;
        }
        const QRect focusRect = option->rect.adjusted(AdwaitaMetrics::SelectionHorizontalInset,
                                                      AdwaitaMetrics::SelectionVerticalInset,
                                                      -AdwaitaMetrics::SelectionHorizontalInset,
                                                      -AdwaitaMetrics::SelectionVerticalInset);
        _renderer->renderFocusRing(painter, focusRect, option->palette, 1.0, AdwaitaMetrics::selectionRadius());
        return true;
    }

    const auto &palette(option->palette);
    auto outlineColor(palette.color(AccentRole));
    const auto focusRectOption = qstyleoption_cast<const QStyleOptionFocusRect *>(option);
    if (focusRectOption && focusRectOption->backgroundColor.isValid()) {
        outlineColor = focusRectOption->backgroundColor;
    }
    outlineColor = outlineColor.lighter(Metrics::Focus_LightenColorValue);

    const auto rect(option->rect.adjusted(0, 0, 0, 1));

    if (rect.width() < 10) {
        return true;
    }

    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setPen(outlineColor);
    painter->drawLine(QPoint(rect.bottomLeft() - QPoint(0, 1)), QPoint(rect.bottomRight() - QPoint(0, 1)));

    return true;
}

//___________________________________________________________________________________
bool Style::drawFrameMenuPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // only draw frame for (expanded) toolbars and QtQuick controls
    // do nothing for other cases, for which frame is rendered via drawPanelMenuPrimitive
    if (qobject_cast<const QToolBar *>(widget)) {
        const auto &palette(option->palette);
        const auto background(_renderer->frameBackgroundColor(palette));
        const auto outline(_renderer->frameOutlineColor(palette));

        const bool hasAlpha(_renderer->hasAlphaChannel(widget));
        _renderer->renderMenuFrame(painter, option->rect, background, outline, hasAlpha);

    } else if (isQtQuickControl(option)) {
        const auto &palette(option->palette);
        const auto background(palette.color(QPalette::Button));
        const auto outline(_renderer->popoverOutline(palette));

        const bool hasAlpha(_renderer->hasAlphaChannel(widget));
        _renderer->renderMenuFrame(painter, option->rect, background, outline, hasAlpha, Qt::Edges(), AdwaitaMetrics::popoverRadius());
    }

    return true;
}

//______________________________________________________________
bool Style::drawFrameGroupBoxPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto frameOption(qstyleoption_cast<const QStyleOptionFrame *>(option));
    if (!frameOption) {
        return true;
    }

    // no frame for flat groupboxes
    if (frameOption->features & QStyleOptionFrame::Flat) {
        return true;
    }

    // normal frame
    const auto &palette(option->palette);
    const auto background(palette.color(QPalette::Window));
    const auto outline(_renderer->shadowColor(palette, AdwaitaMetrics::CardBorderAlpha));
    const qreal radius = widget && qobject_cast<const QDialog *>(widget->parentWidget()) ? AdwaitaMetrics::dialogRadius() : AdwaitaMetrics::cardRadius();

    /*
     * need to reset painter's clip region in order to paint behind textbox label
     * (was taken out in QCommonStyle)
     */

    painter->setClipRegion(option->rect.adjusted(-1, -1, 1, 1));
    _renderer->renderFrame(painter, option->rect, background, outline, radius);

    return true;
}

//___________________________________________________________________________________
bool Style::drawFrameTabWidgetPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // The pages sit in a card under the tab bar, so a page reads apart from the
    // window around it.
    if (!BigPrivate::drawsTabCard(qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option), widget)) {
        return true;
    }

    // Only the edge: the page keeps the window's surface, translucent or not.
    _renderer->renderFrame(painter, option->rect, QColor(), _renderer->frameOutlineColor(option->palette), AdwaitaMetrics::cardRadius());
    return true;
}

//___________________________________________________________________________________
bool Style::drawFrameWindowPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    // copy rect and palette
    const auto &rect(option->rect);
    const auto &palette(option->palette);
    const State state(option->state);
    const bool selected(state & State_Selected);

    // render frame outline
    const auto outline(_renderer->frameOutlineColor(palette, false, selected));
    _renderer->renderMenuFrame(painter, rect, QColor(), outline);

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorArrowPrimitive(ArrowOrientation orientation, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // store rect and palette
    const auto &rect(option->rect);
    QPalette palette(option->palette);

    // store state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    bool mouseOver(enabled && (state & State_MouseOver));
    bool hasFocus(enabled && (state & State_HasFocus));

    // detect special buttons
    const bool inTabBar(widget && qobject_cast<const QTabBar *>(widget->parentWidget()));
    const bool inToolButton(qstyleoption_cast<const QStyleOptionToolButton *>(option));

    // color
    QColor color;
    if (inTabBar) {
        // for tabbar arrows one uses animations to get the arrow color
        /*
         * get animation state
         * there is no need to update the engine since this was already done when rendering the frame
         */
        const AnimationMode mode(_animations->widgetStateEngine().buttonAnimationMode(widget));
        const qreal opacity(_animations->widgetStateEngine().buttonOpacity(widget));
        color = _renderer->arrowColor(palette, mouseOver, hasFocus, opacity, mode);

    } else if (mouseOver && !inToolButton) {
        color = _renderer->hoverColor(palette);

    } else if (inToolButton) {
        const bool flat(state & State_AutoRaise);

        // cast option
        const QStyleOptionToolButton *toolButtonOption(static_cast<const QStyleOptionToolButton *>(option));
        const auto menuStyle = BigPrivate::toolButtonMenuArrowStyle(toolButtonOption);
        const bool sunken = state & State_Sunken;
        const bool checked = state & State_On;
        const bool arrowHover = mouseOver && (toolButtonOption->activeSubControls & SC_ToolButtonMenu);
        if (flat && menuStyle != BigPrivate::ToolButtonMenuArrowStyle::None) {
            if (sunken && !mouseOver) {
                color = palette.color(QPalette::HighlightedText);
            } else if (checked && !mouseOver) {
                color = _renderer->arrowColor(palette, QPalette::WindowText);
            } else if (checked && arrowHover) {
                // If the button is checked we have a focus color tinted background on hover
                color = palette.color(QPalette::HighlightedText);
            } else {
                // for menu arrows in flat toolbutton one uses animations to get the arrow color
                // handle arrow over animation
                _animations->toolButtonEngine().updateState(widget, AnimationHover, arrowHover);

                const bool animated(_animations->toolButtonEngine().isAnimated(widget, AnimationHover));
                const qreal opacity(_animations->toolButtonEngine().opacity(widget, AnimationHover));

                color = _renderer->arrowColor(palette, arrowHover, false, opacity, animated ? AnimationHover : AnimationNone);
            }

        } else if (flat) {
            if (sunken && hasFocus && !mouseOver) {
                color = palette.color(QPalette::WindowText);
            } else {
                color = _renderer->arrowColor(palette, QPalette::WindowText);
            }

        } else {
            color = _renderer->arrowColor(palette, QPalette::ButtonText);
        }

    } else {
        color = _renderer->arrowColor(palette, QPalette::WindowText);
    }

    // render
    if (BigPrivate::isUrlNavigatorToggleButton(widget)) {
        _renderer->renderArrow(painter,
                               centerRect(rect, AdwaitaMetrics::UrlNavigatorToggleArrowSize, AdwaitaMetrics::UrlNavigatorToggleArrowSize),
                               color,
                               orientation);
    } else {
        _renderer->renderArrow(painter, rect, color, orientation);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorHeaderArrowPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    const auto headerOption(qstyleoption_cast<const QStyleOptionHeader *>(option));
    const State &state(option->state);

    // arrow orientation
    ArrowOrientation orientation(ArrowNone);
    if (state & State_UpArrow || (headerOption && headerOption->sortIndicator == QStyleOptionHeader::SortUp)) {
        orientation = ArrowUp;
    } else if (state & State_DownArrow || (headerOption && headerOption->sortIndicator == QStyleOptionHeader::SortDown)) {
        orientation = ArrowDown;
    }
    if (orientation == ArrowNone) {
        return true;
    }

    // invert arrows if requested by (hidden) options
    if (StyleConfigData::viewInvertSortIndicator()) {
        orientation = (orientation == ArrowUp) ? ArrowDown : ArrowUp;
    }

    // state, rect and palette
    const auto &rect(option->rect);
    const auto &palette(option->palette);

    // define color and polygon for drawing arrow
    const auto color = _renderer->arrowColor(palette, QPalette::ButtonText);

    // render
    _renderer->renderArrow(painter, rect, color, orientation);

    return true;
}

//______________________________________________________________
bool Style::drawPanelButtonCommandPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const bool isQuickControl = isQtQuickControl(option);
    const QObject *animationTarget = isQuickControl ? option->styleObject : static_cast<const QObject *>(widget);

    // button state
    bool enabled = option->state & QStyle::State_Enabled;
    bool activeFocus = option->state & QStyle::State_HasFocus;
    // Using `widget->focusProxy() == nullptr` to work around a possible Qt bug
    // where buttons that have a focusProxy still show focus.
    bool visualFocus = BigPrivate::buttonHasVisualFocus(widget,
                                                        activeFocus && option->state & QStyle::State_KeyboardFocusChange
                                                            && (widget == nullptr || widget->focusProxy() == nullptr));
    bool hovered = option->state & QStyle::State_MouseOver;
    bool down = option->state & QStyle::State_Sunken;
    bool checked = option->state & QStyle::State_On;
    bool flat = false;
    bool defaultButton = false;
    bool roundButton = widget ? widget->property(PropertyNames::roundButton).toBool() : false;
    if (!roundButton && option->styleObject) {
        roundButton = option->styleObject->property(PropertyNames::roundButton).toBool();
    }

    // Buttons touching side by side are drawn as one linked group.
    bool linkedLeft = false;
    bool linkedRight = false;
    if (widget && widget->parentWidget()) {
        const QRect geometry = widget->geometry();
        // The parent's own child list: a paint allocates nothing for it.
        for (QObject *child : widget->parentWidget()->children()) {
            const auto sibling = qobject_cast<QAbstractButton *>(child);
            if (!sibling || sibling == widget || !sibling->isVisible()) {
                continue;
            }
            const QRect siblingGeometry = sibling->geometry();
            const int verticalOverlap = qMin(geometry.bottom(), siblingGeometry.bottom()) - qMax(geometry.top(), siblingGeometry.top()) + 1;
            if (verticalOverlap < qMin(geometry.height(), siblingGeometry.height()) / 2) {
                continue;
            }
            linkedLeft = linkedLeft || siblingGeometry.right() + 1 == geometry.left();
            linkedRight = linkedRight || geometry.right() + 1 == siblingGeometry.left();
        }
    }

    const auto buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (buttonOption) {
        flat = buttonOption->features & QStyleOptionButton::Flat;
        defaultButton = bool(buttonOption->features & QStyleOptionButton::DefaultButton);
    }
    if (const auto control = isQuickControl ? BigPrivate::highlightedQuickButton(option) : nullptr) {
        defaultButton = !flat;
        visualFocus = control->property("visualFocus").toBool();
    }

    // NOTE: Using focus animation for bg down because the pressed animation only works on press when enabled for buttons and not on release.
    _animations->widgetStateEngine().updateState(animationTarget, AnimationFocus, down && enabled);
    // Visual focus has a channel of its own; the pen channel is the hover.
    _animations->widgetStateEngine().updateState(animationTarget, AnimationHover, (hovered || down) && enabled);
    _animations->widgetStateEngine().updateVisualFocus(animationTarget, visualFocus && enabled);
    qreal bgAnimation = _animations->widgetStateEngine().opacity(animationTarget, AnimationFocus);
    qreal penAnimation = _animations->widgetStateEngine().opacity(animationTarget, AnimationHover);
    const qreal focusAnimation = _animations->widgetStateEngine().visualFocusOpacity(animationTarget);

    ButtonFrameState stateProperties;
    stateProperties.enabled = enabled;
    stateProperties.visualFocus = visualFocus;
    stateProperties.hovered = hovered;
    stateProperties.down = down;
    stateProperties.checked = checked;
    stateProperties.flat = flat;
    const bool destructive = !flat && BigPrivate::isDestructiveDialogButton(widget);
    stateProperties.destructiveTint = destructive ? AdwaitaMetrics::destructiveTint().first : QColor();
    // libadwaita's opaque destructive fill is a semantic face, as the default button's.
    const bool opaqueDestructive = destructive && !stateProperties.destructiveTint.isValid();
    stateProperties.defaultButton = defaultButton || opaqueDestructive;
    stateProperties.isActiveWindow = widget ? widget->isActiveWindow() : true;
    stateProperties.roundButton = roundButton;
    stateProperties.linkedLeft = linkedLeft;
    stateProperties.linkedRight = linkedRight;

    auto framePalette = BigPrivate::buttonFramePalette(option, isQuickControl ? nullptr : widget);
    if (opaqueDestructive) {
        framePalette = BigPrivate::destructiveButtonPalette(framePalette);
    } else if (defaultButton && !flat) {
        framePalette = BigPrivate::defaultButtonPalette(framePalette);
    }
    _renderer->renderButtonFrame(painter, option->rect, framePalette, stateProperties, bgAnimation, penAnimation, focusAnimation);

    return true;
}

//______________________________________________________________
bool Style::drawPanelButtonToolPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // button state
    bool enabled = option->state & QStyle::State_Enabled;
    bool activeFocus = option->state & QStyle::State_HasFocus;
    bool visualFocus = BigPrivate::buttonHasVisualFocus(widget,
                                                        activeFocus && option->state & QStyle::State_KeyboardFocusChange
                                                            && (widget == nullptr || widget->focusProxy() == nullptr));
    bool hovered = option->state & QStyle::State_MouseOver;
    bool down = option->state & QStyle::State_Sunken;
    bool checked = option->state & QStyle::State_On;
    bool flat = option->state & QStyle::State_AutoRaise;
    if (BigPrivate::isUrlNavigatorWidget(widget)) {
        flat = true;
    }
    if (flat && BigPrivate::isDolphinStatusBarSpaceButton(widget) && !hovered && !down && !checked && !visualFocus) {
        return true;
    }
    const bool squareButton = BigPrivate::isCalendarNavigationButton(widget);
    bool roundButton = widget && widget->property(PropertyNames::roundButton).toBool();
    if (!roundButton && option->styleObject) {
        roundButton = option->styleObject->property(PropertyNames::roundButton).toBool();
    }

    // NOTE: Using focus animation for bg down because the pressed animation only works on press when enabled for buttons and not on release.
    _animations->widgetStateEngine().updateState(widget, AnimationFocus, down && enabled);
    // Visual focus has a channel of its own; the pen channel is the hover.
    _animations->widgetStateEngine().updateState(widget, AnimationHover, (hovered || down) && enabled);
    _animations->widgetStateEngine().updateVisualFocus(widget, visualFocus && enabled);
    qreal bgAnimation = _animations->widgetStateEngine().opacity(widget, AnimationFocus);
    qreal penAnimation = _animations->widgetStateEngine().opacity(widget, AnimationHover);
    const qreal focusAnimation = _animations->widgetStateEngine().visualFocusOpacity(widget);

    QRect baseRect = option->rect;
    // adjust frame in case of menu
    const auto menuStyle = BigPrivate::toolButtonMenuArrowStyle(option);
    if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::SubControl) {
        // NOTE: working around weird issue with flat toolbuttons having unusually wide rects
        const auto clipRect = baseRect.adjusted(0, 0, flat ? -Metrics::ToolButton_InlineIndicatorWidth - Metrics::ToolButton_ItemSpacing * 2 : 0, 0);
        painter->setClipRect(visualRect(option, clipRect));
        baseRect.adjust(0, 0, AdwaitaMetrics::frameRadius() + PenWidth::Shadow, 0);
        baseRect = visualRect(option, baseRect);
    }

    ButtonFrameState stateProperties;
    stateProperties.enabled = enabled;
    stateProperties.visualFocus = visualFocus;
    stateProperties.hovered = hovered;
    stateProperties.down = down;
    stateProperties.checked = checked;
    stateProperties.flat = flat;
    stateProperties.isActiveWindow = widget ? widget->isActiveWindow() : true;
    stateProperties.roundButton = roundButton;
    stateProperties.squareButton = squareButton;
    stateProperties.compactToolBarButton = AdwaitaMetrics::isAdwaitaCompactMode() && widget && qobject_cast<const QToolBar *>(widget->parentWidget());
    stateProperties.toolBarButton = BigPrivate::isToolBarButton(option, widget);

    const auto framePalette = BigPrivate::buttonFramePalette(option, widget);
    _renderer->renderButtonFrame(painter, baseRect, framePalette, stateProperties, bgAnimation, penAnimation, focusAnimation);
    if (painter->hasClipping()) {
        painter->setClipping(false);
    }

    return true;
}

//______________________________________________________________
bool Style::drawTabBarPanelButtonToolPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // copy palette and rect
    auto rect(option->rect);

    // static_cast is safe here since check was already performed in calling function
    const QTabBar *tabBar(static_cast<QTabBar *>(widget->parentWidget()));

    // overlap.
    // subtract 1, because of the empty pixel left the tabwidget frame
    const int overlap(Metrics::TabBar_BaseOverlap - 1);

    // adjust rect based on tabbar shape
    switch (tabBar->shape()) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        rect.adjust(0, 0, 0, -overlap);
        break;

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        rect.adjust(0, overlap, 0, 0);
        break;

    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        rect.adjust(0, 0, -overlap, 0);
        break;

    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        rect.adjust(overlap, 0, 0, 0);
        break;

    default:
        break;
    }

    // get the relevant palette
    const QWidget *parent(tabBar->parentWidget());
    if (qobject_cast<const QTabWidget *>(parent)) {
        parent = parent->parentWidget();
    }
    const auto &palette(parent ? parent->palette() : QApplication::palette());
    const auto color = hasAlteredBackground(parent) ? _renderer->frameBackgroundColor(palette) : palette.color(QPalette::Window);

    // render flat background
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawRect(rect);

    return true;
}

//___________________________________________________________________________________
bool Style::drawPanelScrollAreaCornerPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // make sure background role matches viewport
    const QAbstractScrollArea *scrollArea;
    if ((scrollArea = qobject_cast<const QAbstractScrollArea *>(widget)) && scrollArea->viewport()) {
        // need to adjust clipRect in order not to render outside of frame
        const int frameWidth(pixelMetric(PM_DefaultFrameWidth, nullptr, scrollArea));
        painter->setClipRect(insideMargin(scrollArea->rect(), frameWidth));
        painter->setBrush(scrollArea->viewport()->palette().color(scrollArea->viewport()->backgroundRole()));
        painter->setPen(Qt::NoPen);
        painter->drawRect(option->rect);
        return true;
    } else {
        return false;
    }
}

//___________________________________________________________________________________
bool Style::drawPanelMenuPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    /*
     * do nothing if menu is embedded in another widget
     * this corresponds to having a transparent background
     */
    if (widget && !widget->isWindow()) {
        return true;
    }

    const auto &palette(option->palette);
    const bool hasAlpha(_renderer->hasAlphaChannel(widget));
    const auto seamlessEdges = _renderer->menuSeamlessEdges(widget);
    auto background(palette.color(QPalette::Button));
    auto outline(_renderer->popoverOutline(palette));

    painter->save();

    if (AdwaitaMetrics::menuOpacity() < 1.0) {
        if (widget && widget->isWindow()) {
            painter->setCompositionMode(QPainter::CompositionMode_Source);
        }
        background.setAlphaF(AdwaitaMetrics::menuOpacity());
        outline = _renderer->alphaColor(palette.color(QPalette::WindowText), 0.25);
    }

    _renderer->renderMenuFrame(painter,
                               option->rect,
                               background,
                               outline,
                               hasAlpha,
                               seamlessEdges,
                               AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuPopoverRadius : AdwaitaMetrics::popoverRadius());

    painter->restore();

    return true;
}

//___________________________________________________________________________________
bool Style::drawPanelTipLabelPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // force registration of widget
    if (widget && widget->window()) {
        _windowShadows->registerWidget(widget->window(), true);
    }

    const auto &palette(option->palette);
    auto background = palette.color(QPalette::ToolTipBase);
    auto outline = KColorUtils::mix(palette.color(QPalette::ToolTipBase), palette.color(QPalette::ToolTipText), 0.25);
    background.setAlphaF(background.alphaF() * AdwaitaMetrics::ToolTipBackgroundAlpha);
    outline = _renderer->alphaColor(palette.color(QPalette::ToolTipText), AdwaitaMetrics::ToolTipBorderAlpha);
    const bool hasAlpha(_renderer->hasAlphaChannel(widget));

    _renderer->renderMenuFrame(painter, option->rect, background, outline, hasAlpha);
    return true;
}

//___________________________________________________________________________________
bool Style::drawPanelItemViewItemPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    if (!viewItemOption) {
        return false;
    }

    const QWidget *actualWidget = widget;
    if (!actualWidget) {
        actualWidget = viewItemOption->widget;
    }

    // try cast widget
    const auto abstractItemView = qobject_cast<const QAbstractItemView *>(actualWidget);

    // store palette and rect
    const QPalette palette(option->palette);
    const bool isCompletionBox = BigPrivate::isCompletionBoxWidget(widget);
    const bool isNavigationSidebar = BigPrivate::isNavigationSidebarItem(widget, viewItemOption);
    const auto navigationSidebarView =
        isNavigationSidebar ? BigPrivate::itemViewForWidget(widget ? widget : qobject_cast<const QWidget *>(viewItemOption->styleObject)) : nullptr;
    auto rect(option->rect);

    const auto treeItemView = qobject_cast<const QTreeView *>(actualWidget);
    auto viewItemPosition = viewItemOption->viewItemPosition;
    if (abstractItemView && abstractItemView->selectionBehavior() != QAbstractItemView::SelectRows) {
        viewItemPosition = QStyleOptionViewItem::OnlyOne;
    }
    if (treeItemView && treeItemView->header()) {
        // If the last column is very narrow, there won't be enough room to draw the rounded border,
        // so in that case remove move everything in the second to last column
        // And the same case is valid for the first column
        const int thisColumn = treeItemView->header()->visualIndex(viewItemOption->index.column());
        int prevColumn = thisColumn - 1;
        int nextColumn = thisColumn + 1;

        // ignore hidden columns when trying to find prev and next
        while (prevColumn > 0 && treeItemView->isColumnHidden(prevColumn)) {
            prevColumn--;
        }
        const int count = treeItemView->header()->count();
        while (nextColumn < count - 1 && treeItemView->isColumnHidden(nextColumn)) {
            nextColumn++;
        }

        // Make sure to check that the column exists, since columnWidth will report 0 for nonexistent columns too!
        if (treeItemView->columnViewportPosition(prevColumn) != -1) {
            if (viewItemPosition != QStyleOptionViewItem::Beginning && viewItemPosition != QStyleOptionViewItem::OnlyOne
                && treeItemView->columnWidth(prevColumn) < AdwaitaMetrics::frameRadius()) {
                rect.setX(rect.x() + AdwaitaMetrics::frameRadius());
            }
        }
        if (treeItemView->columnViewportPosition(thisColumn) != -1) {
            if (treeItemView->columnWidth(thisColumn) < AdwaitaMetrics::frameRadius()) {
                if (viewItemPosition == QStyleOptionViewItem::Beginning) {
                    rect.setWidth(rect.width() + AdwaitaMetrics::frameRadius());
                } else {
                    rect.setX(rect.x() - AdwaitaMetrics::frameRadius());
                }
            }
        }
        if (treeItemView->columnViewportPosition(nextColumn) != -1) {
            if (viewItemPosition != QStyleOptionViewItem::End && treeItemView->columnWidth(nextColumn) < AdwaitaMetrics::frameRadius()) {
                rect.setWidth(rect.width() - AdwaitaMetrics::frameRadius());
            }
        }
    }

    // store flags
    const State &state(option->state);
    const bool mouseOver((state & State_MouseOver) && (!abstractItemView || abstractItemView->selectionMode() != QAbstractItemView::NoSelection));
    const bool selected(state & State_Selected);
    const bool enabled(state & State_Enabled);
    const bool active(state & State_Active);

    const bool hasCustomBackground = viewItemOption->backgroundBrush.style() != Qt::NoBrush && !selected;
    const bool hasSolidBackground = !hasCustomBackground || viewItemOption->backgroundBrush.style() == Qt::SolidPattern;
    const bool hasAlternateBackground(viewItemOption->features & QStyleOptionViewItem::Alternate);

    const bool hasDefaultCalendarHeader = viewItemOption->backgroundBrush.color() == palette.color(QPalette::AlternateBase);
    if (BigPrivate::isCalendarCell(widget) && viewItemOption->index.row() == 0 && hasDefaultCalendarHeader) {
        painter->fillRect(rect, palette.brush(QPalette::Base));
        return true;
    }

    // do nothing if no background is to be rendered
    if (!(mouseOver || selected || hasCustomBackground || hasAlternateBackground)) {
        return true;
    }

    // define color group
    QPalette::ColorGroup colorGroup;
    if (enabled) {
        colorGroup = active ? QPalette::Active : QPalette::Inactive;
    } else {
        colorGroup = QPalette::Disabled;
    }

    // render alternate background
    if (hasAlternateBackground) {
        painter->setPen(Qt::NoPen);
        _renderer->renderViewItemPosition(painter,
                                          viewItemPosition,
                                          viewItemOption->direction,
                                          option->rect,
                                          palette.color(colorGroup, QPalette::AlternateBase),
                                          QColor());
    }

    // stop here if no highlight is needed
    if (!(mouseOver || selected || hasCustomBackground)) {
        return true;
    }

    // render custom background
    if (hasCustomBackground && !hasSolidBackground) {
        painter->setBrushOrigin(viewItemOption->rect.topLeft());
        _renderer
            ->renderViewItemPosition(painter, viewItemPosition, viewItemOption->direction, viewItemOption->rect, viewItemOption->backgroundBrush, QColor());
        return true;
    }

    // render selection
    if (!hasCustomBackground) {
        if (navigationSidebarView && navigationSidebarView->viewport()) {
            const QRect viewportRect = navigationSidebarView->viewport()->rect();
            rect.setLeft(viewportRect.left());
            rect.setRight(viewportRect.right());
        }
        const int horizontalInset = isNavigationSidebar ? AdwaitaMetrics::NavigationSidebarHorizontalInset : AdwaitaMetrics::SelectionHorizontalInset;
        const int verticalInset = isNavigationSidebar && AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactNavigationSidebarVerticalInset
            : isNavigationSidebar                                                               ? AdwaitaMetrics::NavigationSidebarVerticalInset
                                                                                                : AdwaitaMetrics::SelectionVerticalInset;
        rect.adjust(horizontalInset, verticalInset, -horizontalInset, -verticalInset);
    }

    // Qt Quick labels a selected row in the selection text: where that reads on
    // the plane the row is GTK's neutral sidebar row, else the active accent.
    const bool quickSelection = selected && !hasCustomBackground && !isNavigationSidebar && isQtQuickControl(option);
    const bool quickAccent =
        quickSelection && BigPrivate::contrastRatio(_renderer->selectionTextColor(), palette.color(QPalette::Active, QPalette::Window)) < 4.5;
    const bool neutralRow = isNavigationSidebar || (quickSelection && !quickAccent);

    // define color
    QColor color;
    if (hasCustomBackground && hasSolidBackground) {
        color = viewItemOption->backgroundBrush.color();
    } else if (quickAccent) {
        color = palette.color(QPalette::Active, AccentRole);
    } else {
        color = neutralRow ? palette.color(QPalette::Active, QPalette::WindowText) : palette.color(colorGroup, isCompletionBox ? QPalette::Text : AccentRole);
    }

    // change color to implement mouse over
    if (!hasCustomBackground && !quickAccent) {
        if (selected) {
            const qreal opacity = neutralRow   ? state.testFlag(State_Sunken) ? AdwaitaMetrics::SelectedPressedOverlayAlpha
                    : mouseOver                                             ? AdwaitaMetrics::SelectedHoverOverlayAlpha
                    : AdwaitaMetrics::isAdwaitaCompactMode()                ? AdwaitaMetrics::CompactNavigationSidebarSelectedOverlayAlpha
                                                                            : AdwaitaMetrics::SelectedOverlayAlpha
                : state.testFlag(State_Sunken) ? AdwaitaMetrics::ViewSelectedPressedOverlayAlpha
                : mouseOver                    ? AdwaitaMetrics::ViewSelectedHoverOverlayAlpha
                                               : AdwaitaMetrics::ViewSelectedOverlayAlpha;
            color.setAlphaF(opacity);
        } else if (mouseOver) {
            color = palette.color(isNavigationSidebar ? QPalette::Active : colorGroup, QPalette::WindowText);
            color.setAlphaF(isNavigationSidebar ? state.testFlag(State_Sunken) ? AdwaitaMetrics::PressedOverlayAlpha : AdwaitaMetrics::HoverOverlayAlpha
                                : state.testFlag(State_Sunken) ? AdwaitaMetrics::ViewPressedOverlayAlpha
                                                               : AdwaitaMetrics::ViewHoverOverlayAlpha);
        }
    }

    // A sidebar's current row wears an accent tint BigStyle weighed against
    // the pane and its text, and a bar, so it is told apart without its colour.
    const int currentTint = StyleConfigData::sidebarCurrentTint();
    const bool currentSidebarRow = isNavigationSidebar && selected && !hasCustomBackground && currentTint > 0;
    if (currentSidebarRow) {
        color = palette.color(QPalette::Active, AccentRole);
        color.setAlphaF(currentTint / 100.0);
    }

    // render
    // The row of a settings page list (KPageView) or of an icon-mode sidebar
    // spans the pane with no margin: rounded corners would leave wedges of the
    // pane at its edges, most visible on the first row.
    const auto sidebarListView = qobject_cast<const QListView *>(navigationSidebarView);
    const bool flushIconSidebarRow = sidebarListView && !hasCustomBackground
        && (sidebarListView->viewMode() == QListView::IconMode || sidebarListView->inherits("KDEPrivate::KPageListView"));
    qreal selectionRadius = -1;
    if (flushIconSidebarRow) {
        selectionRadius = 0;
    } else if (isNavigationSidebar && AdwaitaMetrics::isAdwaitaCompactMode()) {
        selectionRadius = AdwaitaMetrics::CompactNavigationSidebarSelectionRadius;
    }
    _renderer->renderSelection(painter, rect, color, selectionRadius);

    if (currentSidebarRow) {
        QRect bar(0, 0, AdwaitaMetrics::SidebarCurrentBarWidth, rect.height() / 2);
        bar.moveTop(rect.top() + (rect.height() - bar.height()) / 2);
        bar.moveLeft(viewItemOption->direction == Qt::RightToLeft ? rect.right() - bar.width() + 1 : rect.left());
        painter->fillRect(bar, palette.color(QPalette::Active, QPalette::Link));
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorCheckBoxPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const QObject *styleObject = widget ? widget : option->styleObject;
    const bool quickControl = isQtQuickControl(option); // registers it with widgetStateEngine.

    // copy rect and palette
    const auto &rect(option->rect);
    const auto palette = quickControl ? BigPrivate::quickMarkPalette(option->palette) : option->palette;

    // store flags
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool sunken(state & State_Sunken);
    const bool mouseOver(enabled && (state & State_MouseOver));

    // checkbox state
    CheckBoxState checkBoxState(CheckOff);
    if (state & State_NoChange) {
        checkBoxState = CheckPartial;
    } else if (state & State_On) {
        checkBoxState = CheckOn;
    }

    // animation state
    _animations->widgetStateEngine().updateState(styleObject, AnimationHover, mouseOver);
    auto target = checkBoxState;
    _animations->widgetStateEngine().updateState(styleObject, AnimationPressed, checkBoxState != CheckOff);
    if (_animations->widgetStateEngine().isAnimated(styleObject, AnimationPressed)) {
        checkBoxState = CheckAnimated;
    }
    const qreal animation(_animations->widgetStateEngine().opacity(styleObject, AnimationPressed));

    // render
    _renderer->renderCheckBoxBackground(painter, rect, palette, checkBoxState, mouseOver, hasHighlightNeutral(widget, option, mouseOver), sunken, animation);
    _renderer->renderCheckBox(painter, rect, palette, checkBoxState, target, animation);
    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorRadioButtonPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const QObject *styleObject = widget ? widget : option->styleObject;
    const bool quickControl = isQtQuickControl(option); // registers it with widgetStateEngine.

    // copy rect and palette
    const auto &rect(option->rect);
    const auto palette = quickControl ? BigPrivate::quickMarkPalette(option->palette) : option->palette;

    // store flags
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool sunken(state & State_Sunken);
    const bool mouseOver(enabled && (state & State_MouseOver));

    // radio button state
    RadioButtonState radioButtonState((state & State_On) ? RadioOn : RadioOff);

    // animation state
    _animations->widgetStateEngine().updateState(styleObject, AnimationHover, mouseOver);
    _animations->widgetStateEngine().updateState(styleObject, AnimationPressed, radioButtonState != RadioOff);
    if (_animations->widgetStateEngine().isAnimated(styleObject, AnimationPressed)) {
        radioButtonState = RadioAnimated;
    }
    const qreal animation(_animations->widgetStateEngine().opacity(styleObject, AnimationPressed));

    // colors

    // render
    _renderer->renderRadioButtonBackground(painter,
                                           rect,
                                           palette,
                                           radioButtonState,
                                           mouseOver,
                                           hasHighlightNeutral(styleObject, option, mouseOver),
                                           sunken,
                                           animation);
    _renderer->renderRadioButton(painter, rect, palette, radioButtonState, animation);

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorButtonDropDownPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto complexOption(qstyleoption_cast<const QStyleOptionComplex *>(option));
    if (!complexOption || !(complexOption->subControls & SC_ToolButtonMenu)) {
        return true;
    }

    // button state
    bool enabled = option->state & QStyle::State_Enabled;
    bool activeFocus = option->state & QStyle::State_HasFocus;
    bool visualFocus = BigPrivate::buttonHasVisualFocus(widget,
                                                        activeFocus && option->state & QStyle::State_KeyboardFocusChange
                                                            && (widget == nullptr || widget->focusProxy() == nullptr));
    bool hovered = option->state & QStyle::State_MouseOver;
    bool down = option->state & QStyle::State_Sunken;
    bool checked = option->state & QStyle::State_On;
    bool flat = option->state & QStyle::State_AutoRaise;

    // update animation state
    // NOTE: Using focus animation for bg down because the pressed animation only works on press when enabled for buttons and not on release.
    _animations->widgetStateEngine().updateState(widget, AnimationFocus, down && enabled);
    // Visual focus has a channel of its own; the pen channel is the hover.
    _animations->widgetStateEngine().updateState(widget, AnimationHover, (hovered || down) && enabled);
    _animations->widgetStateEngine().updateVisualFocus(widget, visualFocus && enabled);
    qreal bgAnimation = _animations->widgetStateEngine().opacity(widget, AnimationFocus);
    qreal penAnimation = _animations->widgetStateEngine().opacity(widget, AnimationHover);
    const qreal focusAnimation = _animations->widgetStateEngine().visualFocusOpacity(widget);

    QRect baseRect = option->rect;
    const auto clipRect = visualRect(option, baseRect);
    painter->setClipRect(clipRect);
    baseRect.adjust(-AdwaitaMetrics::frameRadius() - qRound(PenWidth::Shadow), 0, 0, 0);
    baseRect = visualRect(option, baseRect);

    ButtonFrameState stateProperties;
    stateProperties.enabled = enabled;
    stateProperties.visualFocus = visualFocus;
    stateProperties.hovered = hovered;
    stateProperties.down = down;
    stateProperties.checked = checked;
    stateProperties.flat = flat;
    stateProperties.isActiveWindow = widget ? widget->isActiveWindow() : true;
    stateProperties.toolBarButton = BigPrivate::isToolBarButton(option, widget);

    _renderer->renderButtonFrame(painter, baseRect, option->palette, stateProperties, bgAnimation, penAnimation, focusAnimation);

    if (painter->hasClipping()) {
        painter->setClipping(false);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorTabClosePrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool hovered(enabled && (state & State_MouseOver));
    const bool sunken(enabled && (state & State_Sunken));
    _animations->widgetStateEngine().updateState(widget, AnimationHover, hovered);
    _animations->widgetStateEngine().updateState(widget, AnimationFocus, sunken);
    const qreal hoverOpacity = _animations->widgetStateEngine().opacity(widget, AnimationHover);
    const qreal pressedOpacity = _animations->widgetStateEngine().opacity(widget, AnimationFocus);
    const auto animationProgress = [](qreal opacity, bool isActive) {
        return opacity == AnimationData::OpacityInvalid ? (isActive ? 1.0 : 0.0) : qBound(0.0, opacity, 1.0);
    };
    const qreal hoverProgress = animationProgress(hoverOpacity, hovered);
    const qreal pressedProgress = animationProgress(pressedOpacity, sunken);

    bool isSelectedTab = true;
    if (widget) {
        if (const auto tabBar = qobject_cast<const QTabBar *>(widget->parentWidget())) {
            const int tabIndex = tabBar->tabAt(widget->geometry().center());
            isSelectedTab = tabIndex < 0 || tabIndex == tabBar->currentIndex();
        }
    }
    if (!isSelectedTab && hoverProgress <= 0) {
        return true;
    }
    const qreal backgroundAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverProgress
        + (AdwaitaMetrics::PressedOverlayAlpha - AdwaitaMetrics::HoverOverlayAlpha * hoverProgress) * pressedProgress;
    if (backgroundAlpha > 0) {
        const auto background = _renderer->alphaColor(option->palette.color(QPalette::WindowText), backgroundAlpha);
        painter->setPen(Qt::NoPen);
        painter->setBrush(background);
        painter->drawEllipse(QRectF(option->rect));
    }
    auto foreground = option->palette.color(QPalette::WindowText);
    const qreal visibility =
        isSelectedTab ? AdwaitaMetrics::TabCloseRestingAlpha + (1.0 - AdwaitaMetrics::TabCloseRestingAlpha) * hoverProgress : hoverProgress;
    foreground.setAlphaF(foreground.alphaF() * (enabled ? visibility : AdwaitaMetrics::DisabledOpacity));
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(foreground);

    // Match Adwaita's filled window-close-symbolic silhouette instead of
    // approximating it with two thin strokes.
    QPainterPath closePath;
    closePath.moveTo(4, 4);
    closePath.lineTo(5.03125, 4);
    closePath.cubicTo(5.285156, 4.011719, 5.542969, 4.128906, 5.71875, 4.3125);
    closePath.lineTo(8, 6.59375);
    closePath.lineTo(10.3125, 4.3125);
    closePath.cubicTo(10.578125, 4.082031, 10.757812, 4.007812, 11, 4);
    closePath.lineTo(12, 4);
    closePath.lineTo(12, 5);
    closePath.cubicTo(12, 5.285156, 11.964844, 5.550781, 11.75, 5.75);
    closePath.lineTo(9.46875, 8.03125);
    closePath.lineTo(11.71875, 10.28125);
    closePath.cubicTo(11.90625, 10.46875, 12, 10.734375, 12, 11);
    closePath.lineTo(12, 12);
    closePath.lineTo(11, 12);
    closePath.cubicTo(10.734375, 12, 10.46875, 11.90625, 10.28125, 11.71875);
    closePath.lineTo(8, 9.4375);
    closePath.lineTo(5.71875, 11.71875);
    closePath.cubicTo(5.53125, 11.90625, 5.265625, 12, 5, 12);
    closePath.lineTo(4, 12);
    closePath.lineTo(4, 11);
    closePath.cubicTo(4, 10.734375, 4.09375, 10.46875, 4.28125, 10.28125);
    closePath.lineTo(6.5625, 8.03125);
    closePath.lineTo(4.28125, 5.75);
    closePath.cubicTo(4.070312, 5.554688, 3.976562, 5.28125, 4, 5);
    closePath.closeSubpath();

    const QPointF iconCenter(qRound(QRectF(option->rect).center().x()), qRound(QRectF(option->rect).center().y()));
    const QTransform iconTransform(QTransform::fromTranslate(iconCenter.x() - 8, iconCenter.y() - 8));
    painter->drawPath(iconTransform.map(closePath));
    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorTabTearPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    // cast option and check
    const auto tabOption(qstyleoption_cast<const QStyleOptionTab *>(option));
    if (!tabOption) {
        return true;
    }

    // store palette and rect
    const auto &palette(option->palette);
    auto rect(option->rect);

    const bool reverseLayout(option->direction == Qt::RightToLeft);

    const auto color(_renderer->alphaColor(palette.color(QPalette::WindowText), 0.2));
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setPen(color);
    painter->setBrush(Qt::NoBrush);
    switch (tabOption->shape) {
    case QTabBar::TriangularNorth:
    case QTabBar::RoundedNorth:
        rect.adjust(0, 1, 0, 0);
        if (reverseLayout) {
            painter->drawLine(rect.topRight(), rect.bottomRight());
        } else {
            painter->drawLine(rect.topLeft(), rect.bottomLeft());
        }
        break;

    case QTabBar::TriangularSouth:
    case QTabBar::RoundedSouth:
        rect.adjust(0, 0, 0, -1);
        if (reverseLayout) {
            painter->drawLine(rect.topRight(), rect.bottomRight());
        } else {
            painter->drawLine(rect.topLeft(), rect.bottomLeft());
        }
        break;

    case QTabBar::TriangularWest:
    case QTabBar::RoundedWest:
        rect.adjust(1, 0, 0, 0);
        painter->drawLine(rect.topLeft(), rect.topRight());
        break;

    case QTabBar::TriangularEast:
    case QTabBar::RoundedEast:
        rect.adjust(0, 0, -1, 0);
        painter->drawLine(rect.topLeft(), rect.topRight());
        break;

    default:
        break;
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorToolBarHandlePrimitive(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    // do nothing if disabled from options
    if (!StyleConfigData::toolBarDrawItemSeparator()) {
        return true;
    }

    // store rect and palette
    auto rect(option->rect);
    const auto &palette(option->palette);

    // store state
    const State &state(option->state);
    const bool separatorIsVertical(state & State_Horizontal);

    // define color and render
    const auto color = KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), AdwaitaMetrics::BorderAlpha);
    if (separatorIsVertical) {
        rect.setWidth(Metrics::ToolBar_HandleWidth);
        rect = centerRect(option->rect, rect.size());
        rect.setWidth(3);
        _renderer->renderSeparator(painter, rect, color, separatorIsVertical);

        rect.translate(2, 0);
        _renderer->renderSeparator(painter, rect, color, separatorIsVertical);

    } else {
        rect.setHeight(Metrics::ToolBar_HandleWidth);
        rect = centerRect(option->rect, rect.size());
        rect.setHeight(3);
        _renderer->renderSeparator(painter, rect, color, separatorIsVertical);

        rect.translate(0, 2);
        _renderer->renderSeparator(painter, rect, color, separatorIsVertical);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorToolBarSeparatorPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    /*
     * do nothing if disabled from options
     * also need to check if widget is a combobox, because of Qt hack using 'toolbar' separator primitive
     * for rendering separators in comboboxes
     */
    if (!(StyleConfigData::toolBarDrawItemSeparator() || qobject_cast<const QComboBox *>(widget))) {
        return true;
    }

    // store rect and palette
    const auto &rect(option->rect);
    const auto &palette(option->palette);

    // store state
    const State &state(option->state);
    const bool separatorIsVertical(state & State_Horizontal);

    // define color and render
    const auto color = KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), AdwaitaMetrics::BorderAlpha);
    _renderer->renderSeparator(painter, rect, color, separatorIsVertical);

    return true;
}

//___________________________________________________________________________________
bool Style::drawIndicatorBranchPrimitive(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    // copy rect and palette
    const auto &rect(option->rect);
    const auto &palette(option->palette);

    // state
    const State &state(option->state);
    const bool reverseLayout(option->direction == Qt::RightToLeft);

    // draw expander
    if (state & State_Children) {
        // state
        const bool expanderOpen(state & State_Open);
        const bool enabled(state & State_Enabled);
        const bool mouseOver(enabled && (state & State_MouseOver));

        // expander rect
        int expanderSize = qMin(rect.width(), rect.height());
        expanderSize = qMin(expanderSize, AdwaitaMetrics::TreeExpanderSize);
        const auto arrowRect = centerRect(rect, expanderSize, expanderSize);

        // get orientation from option
        ArrowOrientation orientation;
        if (expanderOpen) {
            orientation = ArrowDown;
        } else if (reverseLayout) {
            orientation = ArrowLeft;
        } else {
            orientation = ArrowRight;
        }

        // color
        auto arrowColor(mouseOver ? _renderer->hoverColor(palette) : _renderer->arrowColor(palette, QPalette::Text));
        const qreal opacity = enabled ? (mouseOver ? 1.0 : AdwaitaMetrics::TreeExpanderOpacity) : AdwaitaMetrics::DisabledOpacity;
        arrowColor.setAlphaF(arrowColor.alphaF() * opacity);

        // render
        _renderer->renderDisclosureArrow(painter, arrowRect, arrowColor, orientation);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawPushButtonLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto buttonOption(qstyleoption_cast<const QStyleOptionButton *>(option));
    if (!buttonOption) {
        return true;
    }

    painter->save();

    // copy palette
    const auto &palette(option->palette);

    // state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool checked(state & State_On);
    const bool sunken(state & (State_On | State_Sunken));
    const bool flat(buttonOption->features & QStyleOptionButton::Flat);
    if (!enabled) {
        painter->setOpacity(painter->opacity() * AdwaitaMetrics::disabledOpacity(flat, checked));
    }
    QPalette contentPalette(palette);
    if (!flat && BigPrivate::isDestructiveDialogButton(widget)) {
        const QColor tintText = AdwaitaMetrics::destructiveTint().second;
        if (tintText.isValid()) {
            contentPalette.setColor(QPalette::ButtonText, tintText);
            contentPalette.setColor(QPalette::WindowText, tintText);
        } else {
            contentPalette = BigPrivate::destructiveButtonPalette(contentPalette);
        }
    } else if ((!flat && ((buttonOption->features & QStyleOptionButton::DefaultButton) || BigPrivate::highlightedQuickButton(option)))
               || (checked && AdwaitaMetrics::tonalButtons())) {
        contentPalette = BigPrivate::defaultButtonPalette(contentPalette);
    }
    if (!enabled) {
        contentPalette.setCurrentColorGroup(QPalette::Active);
    }
    // content
    const bool hasText(!buttonOption->text.isEmpty());
    const bool hasIcon((showIconsOnPushButtons() || !hasText) && !buttonOption->icon.isNull());

    // contents
    auto contentsRect = pushButtonContentsRect(option, widget);

    const QPalette::ColorRole textRole = flat ? QPalette::WindowText : QPalette::ButtonText;

    // menu arrow
    if (buttonOption->features & QStyleOptionButton::HasMenu) {
        // define rect
        auto arrowRect(contentsRect);
        arrowRect.setLeft(contentsRect.right() - Metrics::MenuButton_IndicatorWidth + 1);
        arrowRect = centerRect(arrowRect, Metrics::MenuButton_IndicatorWidth, Metrics::MenuButton_IndicatorWidth);

        contentsRect.setRight(arrowRect.left() - Metrics::Button_ItemSpacing - 1);
        contentsRect.adjust(Metrics::Button_MarginWidth, 0, 0, 0);

        arrowRect = visualRect(option, arrowRect);

        // define color
        const auto arrowColor(_renderer->arrowColor(contentPalette, textRole));
        _renderer->renderArrow(painter, arrowRect, arrowColor, ArrowDown);
    }

    // icon size
    QSize iconSize;
    if (hasIcon) {
        iconSize = buttonOption->iconSize;
        if (!iconSize.isValid()) {
            const int metric(pixelMetric(PM_SmallIconSize, option, widget));
            iconSize = QSize(metric, metric);
        }
    }

    // text size
    const int textFlags(_mnemonics->textFlags() | Qt::AlignCenter);
    const QSize textSize(QFontMetrics(painter->font()).size(textFlags, buttonOption->text));

    // adjust text and icon rect based on options
    QRect iconRect;
    QRect textRect;

    if (hasText && !hasIcon) {
        textRect = contentsRect;
    } else if (hasIcon && !hasText) {
        iconRect = contentsRect;
    } else {
        const int contentsWidth(iconSize.width() + textSize.width() + Metrics::Button_ItemSpacing);
        iconRect = QRect(
            QPoint(contentsRect.left() + (contentsRect.width() - contentsWidth) / 2, contentsRect.top() + (contentsRect.height() - iconSize.height()) / 2),
            iconSize);
        textRect = QRect(QPoint(iconRect.right() + Metrics::ToolButton_ItemSpacing + 1, contentsRect.top() + (contentsRect.height() - textSize.height()) / 2),
                         textSize);
    }

    // handle right to left
    if (iconRect.isValid()) {
        iconRect = visualRect(option, iconRect);
    }
    if (textRect.isValid()) {
        textRect = visualRect(option, textRect);
    }

    // make sure there is enough room for icon
    if (iconRect.isValid()) {
        iconRect = centerRect(iconRect, iconSize);
    }

    // render icon
    if (hasIcon && iconRect.isValid()) {
        // icon state and mode
        const QIcon::State iconState(sunken ? QIcon::On : QIcon::Off);
        const qreal dpr = _renderer->devicePixelRatio(painter);
        const auto pixmap = _renderer->coloredIcon(buttonOption->icon, contentPalette, iconSize, dpr, QIcon::Normal, iconState);
        drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);
    }

    // render text
    if (hasText && textRect.isValid()) {
        drawItemText(painter, textRect, textFlags, contentPalette, true, buttonOption->text, textRole);
    }

    painter->restore();
    return true;
}

bool Style::drawIconButtonControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const auto styleOptionButton = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (!styleOptionButton) {
        return true;
    }

    QStyleOptionButton overlayOption(*styleOptionButton);
    const int buttonIconSize = pixelMetric(QStyle::PM_ButtonIconSize, &overlayOption, widget);
    overlayOption.iconSize = QSize(buttonIconSize, buttonIconSize);

    // Basically pushButtonSizeFromContents.
    QSize overlaySize = overlayOption.iconSize;
    overlaySize = expandSize(overlaySize, Metrics::Button_MarginWidth);
    overlaySize = expandSize(overlaySize, Metrics::Frame_FrameWidth);

    // Fit the overlay button and be able to see at least some part of the icon.
    const QSize minimumSize = overlaySize + QSize(buttonIconSize, buttonIconSize);

    // No room for an overlay, just render the button as a button.
    if (styleOptionButton->rect.size().width() <= minimumSize.width() || styleOptionButton->rect.size().height() <= minimumSize.height()) {
        drawControl(QStyle::CE_PushButton, option, painter, widget);
        return true;
    }

    // Draw original button contents without the frame.
    // TODO Consider SE_PushButtonContents?
    drawPushButtonLabelControl(styleOptionButton, painter, widget);

    // Now draw an edit button into a corner.
    overlayOption.icon = QIcon::fromTheme(QStringLiteral("document-edit"));

    overlayOption.rect.setSize(overlaySize);
    // Paint it into the respective corner.
    if (styleOptionButton->direction == Qt::RightToLeft) {
        overlayOption.rect.moveBottomLeft(styleOptionButton->rect.bottomLeft());
    } else {
        overlayOption.rect.moveBottomRight(styleOptionButton->rect.bottomRight());
    }

    // button state
    const bool enabled = option->state & QStyle::State_Enabled;
    const bool activeFocus = option->state & QStyle::State_HasFocus;
    // Using `widget->focusProxy() == nullptr` to work around a possible Qt bug
    // where buttons that have a focusProxy still show focus.
    const bool visualFocus = BigPrivate::buttonHasVisualFocus(widget,
                                                              activeFocus && option->state & QStyle::State_KeyboardFocusChange
                                                                  && (widget == nullptr || widget->focusProxy() == nullptr));
    const bool hovered = option->state & QStyle::State_MouseOver;
    const bool down = option->state & QStyle::State_Sunken;

    // NOTE: Using focus animation for bg down because the pressed animation only works on press when enabled for buttons and not on release.
    _animations->widgetStateEngine().updateState(widget, AnimationFocus, down && enabled);
    _animations->widgetStateEngine().updateState(widget, AnimationHover, (hovered || down) && enabled);
    _animations->widgetStateEngine().updateVisualFocus(widget, visualFocus && enabled);
    const qreal bgAnimation = _animations->widgetStateEngine().opacity(widget, AnimationFocus);
    const qreal penAnimation = _animations->widgetStateEngine().opacity(widget, AnimationHover);
    const qreal focusAnimation = _animations->widgetStateEngine().visualFocusOpacity(widget);

    ButtonFrameState stateProperties;
    stateProperties.enabled = enabled;
    stateProperties.visualFocus = visualFocus;
    stateProperties.hovered = hovered;
    stateProperties.down = down;
    stateProperties.isActiveWindow = widget ? widget->isActiveWindow() : true;
    stateProperties.roundButton = true;

    _renderer->renderButtonFrame(painter, overlayOption.rect, overlayOption.palette, stateProperties, bgAnimation, penAnimation, focusAnimation);

    drawPushButtonLabelControl(&overlayOption, painter, widget);

    return true;
}

//___________________________________________________________________________________
bool Style::drawToolButtonLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto toolButtonOption(qstyleoption_cast<const QStyleOptionToolButton *>(option));

    // copy rect and palette
    const auto &rect = option->rect;

    // state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool checked(state & State_On);
    const bool sunken(state & (State_On | State_Sunken));
    const bool mouseOver(enabled && (option->state & State_MouseOver));
    const bool flat(state & State_AutoRaise);
    const bool toolBarButton = BigPrivate::isToolBarButton(option, widget);
    BigPrivate::PainterStateSaver painterState(painter);
    QPalette contentPalette(option->palette);
    if (checked && AdwaitaMetrics::tonalButtons()) {
        contentPalette = BigPrivate::defaultButtonPalette(contentPalette);
    } else if (toolBarButton && AdwaitaMetrics::tonalButtons()) {
        contentPalette = BigPrivate::tonalToolBarButtonPalette(contentPalette);
    }
    if (!enabled) {
        painter->setOpacity(painter->opacity() * AdwaitaMetrics::disabledOpacity(flat, checked));
        contentPalette.setCurrentColorGroup(QPalette::Active);
    }

    // contents
    auto contentsRect(rect);
    if (AdwaitaMetrics::raisedRoom()) {
        contentsRect = AdwaitaMetrics::depthContentRect(contentsRect, !flat || toolBarButton);
    }

    const auto menuStyle = BigPrivate::toolButtonMenuArrowStyle(option);
    if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineLarge) {
        // Place contents to the left of the menu arrow.
        const auto arrowRect = toolButtonSubControlRect(toolButtonOption, SC_ToolButtonMenu, widget);
        contentsRect.setRight(contentsRect.right() - arrowRect.width());
    }

    const auto toolButtonStyle = toolButtonOption->toolButtonStyle;
    const bool hasArrow = toolButtonOption->features & QStyleOptionToolButton::Arrow;
    bool hasIcon = toolButtonStyle != Qt::ToolButtonTextOnly && ((!toolButtonOption->icon.isNull() && !toolButtonOption->iconSize.isEmpty()) || hasArrow);
    bool hasText = toolButtonStyle != Qt::ToolButtonIconOnly && !toolButtonOption->text.isEmpty();
    const bool textUnderIcon = hasIcon && hasText && toolButtonStyle == Qt::ToolButtonTextUnderIcon;

    const QSize &availableSize = contentsRect.size();
    const QSize &iconSize = toolButtonOption->iconSize;
    int textFlags(_mnemonics->textFlags());
    const QSize textSize(option->fontMetrics.size(textFlags, toolButtonOption->text));

    // adjust text and icon rect based on options
    QRect iconRect;
    QRect textRect;

    if (availableSize.isEmpty()) {
        hasIcon = false;
        hasText = false;
    }

    if (hasIcon && !hasText) { // icon only
        iconRect = contentsRect;
    } else if (!hasIcon && hasText) { // text only
        textRect = visualRect(option, contentsRect);
        textFlags |= Qt::AlignCenter;
    } else if (textUnderIcon) {
        const int contentsHeight(iconSize.height() + textSize.height() + Metrics::ToolButton_ItemSpacing);
        iconRect = {
            QPoint(contentsRect.left() + (contentsRect.width() - iconSize.width()) / 2, contentsRect.top() + (contentsRect.height() - contentsHeight) / 2),
            iconSize};
        textRect = {QPoint(contentsRect.left() + (contentsRect.width() - textSize.width()) / 2, iconRect.bottom() + Metrics::ToolButton_ItemSpacing + 1),
                    textSize};

        // handle right to left layouts
        iconRect = visualRect(option, iconRect);
        textRect = visualRect(option, textRect);

        textFlags |= Qt::AlignCenter;
    } else if (hasIcon && hasText) {
        const bool leftAlign(widget && widget->property(PropertyNames::toolButtonAlignment).toInt() == Qt::AlignLeft);
        if (leftAlign) {
            const int marginWidth(Metrics::Button_MarginWidth + Metrics::Frame_FrameWidth + 1);
            iconRect = {QPoint(contentsRect.left() + marginWidth, contentsRect.top() + (contentsRect.height() - iconSize.height()) / 2), iconSize};
        } else {
            const int contentsWidth(iconSize.width() + textSize.width() + Metrics::ToolButton_ItemSpacing);
            iconRect = {
                QPoint(contentsRect.left() + (contentsRect.width() - contentsWidth) / 2, contentsRect.top() + (contentsRect.height() - iconSize.height()) / 2),
                iconSize};
        }

        const int padding = (contentsRect.height() - textSize.height()) / 2;
        textRect = {QPoint(iconRect.right() + Metrics::ToolButton_ItemSpacing + 1, contentsRect.top() + padding),
                    QSize(textSize.width(), contentsRect.height() - 2 * padding)};

        // Don't use QRect::isEmpty(). It does not return true if size is 0x0.
        hasText = !textRect.size().isEmpty();

        // handle right to left layouts
        iconRect = visualRect(option, iconRect);
        textRect = visualRect(option, textRect);

        textFlags |= Qt::AlignLeft | Qt::AlignVCenter;
    }

    // render arrow or icon
    if (hasIcon) {
        iconRect = centerRect(iconRect, iconSize);
        if (hasArrow) {
            QStyleOptionToolButton copy(*toolButtonOption);
            copy.rect = iconRect;
            if (!enabled) {
                copy.state |= State_Enabled;
                copy.palette = contentPalette;
            }
            switch (toolButtonOption->arrowType) {
            case Qt::LeftArrow:
                drawPrimitive(PE_IndicatorArrowLeft, &copy, painter, widget);
                break;
            case Qt::RightArrow:
                drawPrimitive(PE_IndicatorArrowRight, &copy, painter, widget);
                break;
            case Qt::UpArrow:
                drawPrimitive(PE_IndicatorArrowUp, &copy, painter, widget);
                break;
            case Qt::DownArrow:
                drawPrimitive(PE_IndicatorArrowDown, &copy, painter, widget);
                break;
            default:
                break;
            }

        } else {
            // icon state and mode
            const QIcon::State iconState(sunken ? QIcon::On : QIcon::Off);
            const QIcon::Mode iconMode = mouseOver && flat ? QIcon::Active : QIcon::Normal;

            const qreal dpr = _renderer->devicePixelRatio(painter);
            const QPixmap pixmap = _renderer->coloredIcon(toolButtonOption->icon, contentPalette, iconSize, dpr, iconMode, iconState);
            drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);
        }
    }

    // render text
    if (hasText) {
        QPalette::ColorRole textRole(QPalette::ButtonText);
        if (flat) {
            textRole = QPalette::WindowText;
        }

        painter->setFont(toolButtonOption->font);
        drawItemText(painter, textRect, textFlags, contentPalette, true, toolButtonOption->text, textRole);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawCheckBoxLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto buttonOption(qstyleoption_cast<const QStyleOptionButton *>(option));
    if (!buttonOption) {
        return true;
    }

    const QObject *styleObject = widget ? widget : option->styleObject;
    isQtQuickControl(option); // registers it with widgetStateEngine.

    // copy palette and rect
    const auto &palette(option->palette);
    const auto &rect(option->rect);

    // store state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);

    // text alignment
    const bool reverseLayout(option->direction == Qt::RightToLeft);
    const Qt::Alignment iconFlags(Qt::AlignVCenter | Qt::AlignLeft);
    const Qt::Alignment textFlags(_mnemonics->textFlags() | Qt::AlignVCenter | (reverseLayout ? Qt::AlignRight : Qt::AlignLeft));

    // text rect
    auto textRect(rect);
    // focus rect
    auto focusRect(rect);

    // render icon
    if (!buttonOption->icon.isNull()) {
        const QIcon::Mode mode(enabled ? QIcon::Normal : QIcon::Disabled);
        const qreal dpr = _renderer->devicePixelRatio(painter);
        const QPixmap pixmap(_renderer->coloredIcon(buttonOption->icon, buttonOption->palette, buttonOption->iconSize, dpr, mode));
        drawItemPixmap(painter, rect, iconFlags, pixmap);

        // adjust rect (copied from QCommonStyle)
        textRect.setLeft(textRect.left() + buttonOption->iconSize.width() + 4);
        textRect = visualRect(option, textRect);
        // shrink, flip and vertically center
        focusRect.setWidth(buttonOption->iconSize.width());
        focusRect = visualRect(option, focusRect);
        focusRect = centerRect(focusRect, buttonOption->iconSize);
    }

    // render text
    if (!buttonOption->text.isEmpty()) {
        textRect = option->fontMetrics.boundingRect(textRect, textFlags, buttonOption->text);
        focusRect.setTop(textRect.top());
        focusRect.setBottom(textRect.bottom());
        if (reverseLayout) {
            focusRect.setLeft(textRect.left());
        } else {
            focusRect.setRight(textRect.right());
        }
        drawItemText(painter, textRect, textFlags, palette, enabled, buttonOption->text, QPalette::WindowText);
    }

    const bool visualFocus = BigPrivate::buttonHasVisualFocus(widget, enabled && (state & State_HasFocus));
    _animations->widgetStateEngine().updateVisualFocus(styleObject, visualFocus);
    const qreal animatedFocusOpacity = _animations->widgetStateEngine().visualFocusOpacity(styleObject);
    const qreal focusOpacity = animatedFocusOpacity == AnimationData::OpacityInvalid ? (visualFocus ? 1.0 : 0.0) : animatedFocusOpacity;
    if (widget) {
        _renderer->renderFocusRing(painter, widget->rect(), palette, focusOpacity, AdwaitaMetrics::checkBoxRadius() + 3);
    }
    return true;
}

//___________________________________________________________________________________
bool Style::drawComboBoxLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const auto comboBoxOption(qstyleoption_cast<const QStyleOptionComboBox *>(option));
    if (!comboBoxOption) {
        return false;
    }

    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool flat(!comboBoxOption->frame);

    const QPalette::ColorRole textRole = flat ? QPalette::WindowText : QPalette::ButtonText;

    QPalette labelPalette(option->palette);
    if (!enabled) {
        const QColor surface = labelPalette.color(QPalette::Active, QPalette::Button);
        labelPalette.setColor(QPalette::Disabled,
                              textRole,
                              KColorUtils::mix(surface, labelPalette.color(QPalette::Active, textRole), AdwaitaMetrics::DisabledOpacity));
    }

    // change pen color directly
    painter->setPen(QPen(labelPalette.color(textRole), 1));

    if (const auto cb = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
        auto editRect = proxy()->subControlRect(CC_ComboBox, cb, SC_ComboBoxEditField, widget);
        if (AdwaitaMetrics::raisedRoom()) {
            editRect = AdwaitaMetrics::depthContentRect(editRect, !flat && !cb->editable);
        }
        painter->save();
        painter->setClipRect(editRect);
        if (!cb->currentIcon.isNull()) {
            QIcon::Mode mode;

            if (!enabled) {
                mode = QIcon::Normal;
            } else {
                mode = QIcon::Normal;
            }

            const qreal dpr = _renderer->devicePixelRatio(painter);
            const QPixmap pixmap = _renderer->coloredIcon(cb->currentIcon, labelPalette, cb->iconSize, dpr, mode);
            auto iconRect(editRect);
            iconRect.setWidth(cb->iconSize.width() + 4);
            iconRect = alignedRect(cb->direction, Qt::AlignLeft | Qt::AlignVCenter, iconRect.size(), editRect);
            proxy()->drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);

            if (cb->direction == Qt::RightToLeft) {
                editRect.translate(-4 - cb->iconSize.width(), 0);
            } else {
                editRect.translate(cb->iconSize.width() + 4, 0);
            }
        }
        if (!cb->currentText.isEmpty() && !cb->editable) {
            proxy()->drawItemText(painter,
                                  editRect.adjusted(1, 0, -1, 0),
                                  visualAlignment(cb->direction, Qt::AlignLeft | Qt::AlignVCenter),
                                  labelPalette,
                                  true,
                                  cb->currentText);
        }
        painter->restore();
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawMenuBarItemControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (!menuItemOption) {
        return true;
    }

    // copy rect and palette
    const auto &rect(option->rect);
    const auto &palette(option->palette);

    // store state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool selected(enabled && (state & State_Selected));
    const bool sunken(enabled && (state & State_Sunken));

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);

    // render hover and focus
    if (selected || sunken) {
        QColor outlineColor;
        QColor backgroundColor;
        backgroundColor = _renderer->alphaColor(palette.color(QPalette::WindowText),
                                                sunken ? AdwaitaMetrics::SelectedPressedOverlayAlpha : AdwaitaMetrics::SelectedOverlayAlpha);
        _renderer->renderFocusRect(painter, rect, backgroundColor, QColor(), {}, AdwaitaMetrics::frameRadius());
    }

    /*
    check if item as an icon, in which case only the icon should be rendered
    consistently with comment in QMenuBarPrivate::calcActionRects
    */
    if (!menuItemOption->icon.isNull()) {
        // icon size is forced to SmallIconSize
        const auto iconSize = pixelMetric(QStyle::PM_SmallIconSize, nullptr, widget);
        const auto iconRect = centerRect(rect, iconSize, iconSize);

        // decide icon mode and state
        QIcon::Mode iconMode;
        QIcon::State iconState;
        if (!enabled) {
            iconMode = QIcon::Disabled;
            iconState = QIcon::Off;

        } else {
            if (sunken) {
                iconMode = QIcon::Selected;
            } else if (selected) {
                iconMode = QIcon::Active;
            } else {
                iconMode = QIcon::Normal;
            }

            iconState = sunken ? QIcon::On : QIcon::Off;
        }

        const qreal dpr = _renderer->devicePixelRatio(painter);
        const auto pixmap = _renderer->coloredIcon(menuItemOption->icon, menuItemOption->palette, iconRect.size(), dpr, iconMode, iconState);
        drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);

    } else {
        // get text rect
        const int textFlags(Qt::AlignCenter | _mnemonics->textFlags());
        const auto textRect = option->fontMetrics.boundingRect(rect, textFlags, menuItemOption->text);

        // render text
        const QPalette::ColorRole role = QPalette::WindowText;
        drawItemText(painter, textRect, textFlags, palette, enabled, menuItemOption->text, role);

    }

    painter->restore();
    return true;
}

//___________________________________________________________________________________
bool Style::drawMenuItemControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (!menuItemOption) {
        return true;
    }
    if (menuItemOption->menuItemType == QStyleOptionMenuItem::EmptyArea) {
        return true;
    }

    // Size should be from sizeFromContents(CT_MenuItem, ...),
    // but with width set to the widest menu item width.
    // see QMenuPrivate::updateActionRects()
    const auto &rect = option->rect;
    QPalette palette(option->palette);

    // store state
    const State &state = option->state;
    const bool enabled = state & State_Enabled;
    const bool selected = enabled && (state & State_Selected);
    const bool sunken = enabled && (state & (State_Sunken));
    const bool reverseLayout = option->direction == Qt::RightToLeft;
    if (!enabled) {
        const QColor disabledForeground = KColorUtils::mix(palette.color(QPalette::Active, QPalette::Window),
                                                           palette.color(QPalette::Active, QPalette::WindowText),
                                                           AdwaitaMetrics::DisabledOpacity);
        for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            palette.setColor(group, QPalette::WindowText, disabledForeground);
        }
    }

    // deal with separators
    if (menuItemOption->menuItemType == QStyleOptionMenuItem::Separator) {
        const bool hasSectionTitle = !menuItemOption->text.isEmpty();
        const int iconWidth = showIconsInMenuItems() ? menuItemOption->maxIconWidth : 0;
        const int indicatorWidth = menuItemOption->menuHasCheckableItems ? AdwaitaMetrics::MenuIndicatorSize : 0;
        const int leadingColumnWidth = qMax(iconWidth, indicatorWidth);
        const int titleInset = leadingColumnWidth > 0 ? leadingColumnWidth + Metrics::MenuItem_ItemSpacing : 0;
        const int separatorMargin = hasSectionTitle ? AdwaitaMetrics::MenuPadding + titleInset : AdwaitaMetrics::MenuMargin;
        auto contentsRect = rect.adjusted(separatorMargin, 0, -separatorMargin, 0);
        QColor separatorColor;
        if (AdwaitaMetrics::menuOpacity() < 1.0) {
            separatorColor = _renderer->alphaColor(palette.color(QPalette::WindowText), _renderer->frameIntensityBias());
        } else {
            separatorColor = _renderer->separatorColor(palette);
        }

        if (hasSectionTitle) { // icon is ignored on purpose
            contentsRect.adjust(0, Metrics::MenuItem_MarginHeight, 0, 0);
            int flags = visualAlignment(option->direction, Qt::AlignLeft) | Qt::AlignVCenter;
            flags |= Qt::TextSingleLine | Qt::TextHideMnemonic | Qt::TextDontClip;
            const auto font = withWeight(menuItemOption->font, QFont::Bold);
            QFontMetrics fm(font);
            auto textRect = fm.boundingRect(contentsRect, flags, menuItemOption->text);
            const auto &labelColor = palette.color(QPalette::Current, QPalette::WindowText);
            painter->setFont(font);
            painter->setBrush(Qt::NoBrush);
            painter->setPen(BigPrivate::readableDimmedText(labelColor, palette.color(QPalette::Button)));
            painter->drawText(textRect, flags, menuItemOption->text);
            // Make spacing between label and line the same as
            // the margin from the label to the left menu outline.
            // This is intentionally not factored into CT_MenuItem
            // size calculations since the line is meant to fill the
            // remaining available area after the label has been rendered.
            const qreal spacing = pixelMetric(PM_MenuHMargin, option, widget) + Metrics::MenuItem_MarginWidth - 1;
            if (reverseLayout) {
                contentsRect.setRight(textRect.left() - spacing);
            } else {
                contentsRect.setLeft(textRect.right() + spacing);
            }
        }

        if (!hasSectionTitle) {
            _renderer->renderSeparator(painter, contentsRect, separatorColor);
        }
        return true;
    }

    // render hover and focus
    if (selected || sunken) {
        QColor color;
        QColor outlineColor;
        color = _renderer->alphaColor(palette.color(QPalette::WindowText),
                                      sunken ? AdwaitaMetrics::SelectedPressedOverlayAlpha : AdwaitaMetrics::SelectedOverlayAlpha);

        Sides sides;
        if (!menuItemOption->menuRect.isNull()) {
            const auto seamlessEdges = _renderer->menuSeamlessEdges(widget);

            if (rect.top() <= menuItemOption->menuRect.top() && !seamlessEdges.testFlag(Qt::TopEdge)) {
                sides |= SideTop;
            }
            if (rect.bottom() >= menuItemOption->menuRect.bottom() && !seamlessEdges.testFlag(Qt::BottomEdge)) {
                sides |= SideBottom;
            }
            if (rect.left() <= menuItemOption->menuRect.left() && !seamlessEdges.testFlag(Qt::LeftEdge)) {
                sides |= SideLeft;
            }
            if (rect.right() >= menuItemOption->menuRect.right() && !seamlessEdges.testFlag(Qt::RightEdge)) {
                sides |= SideRight;
            }
        }

        const QRect highlightRect = AdwaitaMetrics::isAdwaitaCompactMode()
            ? rect.adjusted(AdwaitaMetrics::CompactMenuSelectionHorizontalInset, 0, -AdwaitaMetrics::CompactMenuSelectionHorizontalInset, 0)
            : rect;
        _renderer->renderFocusRect(painter, highlightRect, color, outlineColor, SideTop | SideBottom | SideLeft | SideRight, AdwaitaMetrics::frameRadius());
    }

    // get rect available for contents
    const int horizontalPadding = AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuPadding : AdwaitaMetrics::MenuPadding;
    auto contentsRect(insideMargin(rect, horizontalPadding, Metrics::MenuItem_MarginHeight));

    int iconMetric = 0;
    int iconWidth = 0;
    const bool showIcon(showIconsInMenuItems());
    if (showIcon) {
        iconMetric = pixelMetric(PM_SmallIconSize, option, widget);
        iconWidth = isQtQuickControl(option) ? qMax(iconMetric, menuItemOption->maxIconWidth) : menuItemOption->maxIconWidth;
    }

    // The check indicator and the icon share one leading column, as wide as
    // the wider of the two, which menuItemSizeFromContents() reserves.
    const int indicatorSize = menuItemOption->menuHasCheckableItems ? AdwaitaMetrics::MenuIndicatorSize : 0;
    QRect leadingRect;
    if (const int leadingWidth = qMax(indicatorSize, iconWidth); leadingWidth > 0) {
        leadingRect = QRect(contentsRect.left(), contentsRect.top(), leadingWidth, contentsRect.height());
        contentsRect.setLeft(leadingRect.right() + Metrics::MenuItem_ItemSpacing + 1);
    }

    QRect checkBoxRect;
    if (indicatorSize > 0) {
        checkBoxRect = centerRect(leadingRect, indicatorSize, indicatorSize);
    }

    // An unchecked item with an icon shows the icon in the shared column; the
    // indicator takes the column when it is checked or the item has no icon.
    const bool hasIcon = showIcon && iconWidth > 0 && !menuItemOption->icon.isNull();
    const bool drawsIndicator = menuItemOption->checkType != QStyleOptionMenuItem::NotCheckable && (menuItemOption->checked || !hasIcon);

    if (menuItemOption->checkType != QStyleOptionMenuItem::NotCheckable) {
        checkBoxRect = visualRect(option, checkBoxRect);
        const QColor indicatorColor = palette.color(QPalette::WindowText);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (menuItemOption->checkType == QStyleOptionMenuItem::NonExclusive && menuItemOption->checked) {
            QPainterPath checkPath;
            checkPath.moveTo(checkBoxRect.left() + 2.5, checkBoxRect.center().y());
            checkPath.lineTo(checkBoxRect.left() + 5.5, checkBoxRect.bottom() - 3.0);
            checkPath.lineTo(checkBoxRect.right() - 2.0, checkBoxRect.top() + 3.0);
            QPen checkPen(indicatorColor, 2);
            checkPen.setCapStyle(Qt::RoundCap);
            checkPen.setJoinStyle(Qt::RoundJoin);
            painter->setPen(checkPen);
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(checkPath);
        } else if (menuItemOption->checkType == QStyleOptionMenuItem::Exclusive && drawsIndicator) {
            QColor outlineColor = indicatorColor;
            outlineColor.setAlphaF(0.30 * outlineColor.alphaF());
            painter->setPen(QPen(outlineColor, 1));
            painter->setBrush(Qt::NoBrush);
            painter->drawEllipse(QRectF(checkBoxRect).adjusted(0.5, 0.5, -0.5, -0.5));
            if (menuItemOption->checked) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(indicatorColor);
                painter->drawEllipse(QRectF(checkBoxRect).center(), 3, 3);
            }
        }
        painter->restore();

    } else if (menuItemOption->checkType == QStyleOptionMenuItem::NonExclusive) {
        checkBoxRect = visualRect(option, checkBoxRect);

        // checkbox state

        CheckBoxState state(menuItemOption->checked ? CheckOn : CheckOff);
        _renderer->renderCheckBoxBackground(painter, checkBoxRect, palette, state, selected, false, sunken);
        _renderer->renderCheckBox(painter, checkBoxRect, palette, state, state);

    } else if (menuItemOption->checkType == QStyleOptionMenuItem::Exclusive) {
        checkBoxRect = visualRect(option, checkBoxRect);

        const bool active(menuItemOption->checked);
        _renderer->renderRadioButtonBackground(painter, checkBoxRect, palette, active ? RadioOn : RadioOff, selected, false, sunken);
        _renderer->renderRadioButton(painter, checkBoxRect, palette, active ? RadioOn : RadioOff);
    }

    if (hasIcon && !drawsIndicator) {
        const QRect iconRect = visualRect(option, centerRect(leadingRect, iconMetric, iconMetric));

        // icon mode
        QIcon::Mode mode;
        if (enabled) {
            mode = sunken ? QIcon::Selected : QIcon::Normal;
        } else {
            mode = QIcon::Normal;
        }

        // icon state
        const QIcon::State iconState(sunken ? QIcon::On : QIcon::Off);
        const qreal dpr = _renderer->devicePixelRatio(painter);
        const QPixmap pixmap = _renderer->coloredIcon(menuItemOption->icon, palette, iconRect.size(), dpr, mode, iconState);
        drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);
    }

    // arrow
    const int arrowSize = AdwaitaMetrics::MenuArrowSize;
    QRect arrowRect(contentsRect.right() - arrowSize + 1, contentsRect.top() + (contentsRect.height() - arrowSize) / 2, arrowSize, arrowSize);

    if (menuItemOption->menuItemType == QStyleOptionMenuItem::SubMenu) {
        contentsRect.setRight(arrowRect.left() - Metrics::MenuItem_ItemSpacing - 1);

        // apply right-to-left layout
        arrowRect = visualRect(option, arrowRect);

        // arrow orientation
        const ArrowOrientation orientation(reverseLayout ? ArrowLeft : ArrowRight);

        // color
        auto arrowColor = _renderer->arrowColor(palette, QPalette::WindowText);
        arrowColor = _renderer->alphaColor(arrowColor, AdwaitaMetrics::DimmerOpacity);

        // render
        _renderer->renderArrow(painter, arrowRect, arrowColor, orientation);
    }

    // text
    auto textRect = contentsRect;
    if (!menuItemOption->text.isEmpty()) {
        // adjust textRect
        QString text = menuItemOption->text;
        textRect = centerRect(textRect, textRect.width(), option->fontMetrics.size(_mnemonics->textFlags(), text).height());
        textRect = visualRect(option, textRect);

        // set font
        painter->setFont(menuItemOption->font);

        // color role
        QPalette::ColorRole role = sunken ? QPalette::HighlightedText : QPalette::WindowText;

        // locate accelerator and render
        const int tabPosition(text.indexOf(QLatin1Char('\t')));
        if (tabPosition >= 0) {
            const int textFlags(Qt::AlignVCenter | (reverseLayout ? Qt::AlignLeft : Qt::AlignRight));
            QString accelerator(text.mid(tabPosition + 1));
            text = text.left(tabPosition);
            auto acceleratorPalette = palette;
            // Dimmed beside the label, but text all the same: 4.5:1 on the row,
            // highlighted or not.
            auto row = palette.color(QPalette::Button);
            if (selected || sunken) {
                const auto overlay = sunken ? AdwaitaMetrics::SelectedPressedOverlayAlpha : AdwaitaMetrics::SelectedOverlayAlpha;
                row = KColorUtils::overlayColors(row, _renderer->alphaColor(palette.color(QPalette::WindowText), overlay));
            }
            const QColor acceleratorColor = BigPrivate::readableDimmedText(palette.color(QPalette::WindowText), row);
            for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
                acceleratorPalette.setColor(group, role, acceleratorColor);
            }
            drawItemText(painter, textRect, textFlags, acceleratorPalette, true, accelerator, role);
        }

        // render text
        const int textFlags(Qt::AlignVCenter | (reverseLayout ? Qt::AlignRight : Qt::AlignLeft) | _mnemonics->textFlags());
        textRect = option->fontMetrics.boundingRect(textRect, textFlags, text);
        drawItemText(painter, textRect, textFlags, palette, true, text, role);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawProgressBarControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return true;
    }

    // render groove
    QStyleOptionProgressBar progressBarOption2 = *progressBarOption;
    progressBarOption2.rect = subElementRect(SE_ProgressBarGroove, progressBarOption, widget);
    drawControl(CE_ProgressBarGroove, &progressBarOption2, painter, widget);

    const QObject *styleObject(widget ? widget : progressBarOption->styleObject);

    const bool busy(progressBarOption->minimum == 0 && progressBarOption->maximum == 0);

    // enable busy animations
    // need to check both widget and passed styleObject, used for QML
    if (styleObject && _animations->busyIndicatorEngine().enabled()) {
        // register QML object if defined
        if (!widget && progressBarOption->styleObject) {
            _animations->busyIndicatorEngine().registerWidget(progressBarOption->styleObject);
        }

        _animations->busyIndicatorEngine().setAnimated(styleObject, busy);
    }

    // check if animated and pass to option
    if (_animations->busyIndicatorEngine().isAnimated(styleObject)) {
        progressBarOption2.progress = _animations->busyIndicatorEngine().value();
    }

    // render contents
    progressBarOption2.rect = subElementRect(SE_ProgressBarContents, progressBarOption, widget);
    drawControl(CE_ProgressBarContents, &progressBarOption2, painter, widget);

    // render text
    const bool textVisible(progressBarOption->textVisible);
    if (textVisible && !busy) {
        progressBarOption2.rect = subElementRect(SE_ProgressBarLabel, progressBarOption, widget);
        drawControl(CE_ProgressBarLabel, &progressBarOption2, painter, widget);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawProgressBarContentsControl(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return true;
    }

    // copy rect and palette
    auto rect(option->rect);
    const auto &palette(option->palette);

    // get direction
    const bool horizontal(BigPrivate::isProgressBarHorizontal(progressBarOption));
    const bool inverted(progressBarOption->invertedAppearance);
    bool reverse = horizontal && option->direction == Qt::RightToLeft;
    if (inverted) {
        reverse = !reverse;
    }

    // check if anything is to be drawn
    const bool busy((progressBarOption->minimum == 0 && progressBarOption->maximum == 0));
    if (busy) {
        const int progress(_animations->busyIndicatorEngine().value());

        const auto &first = palette.color(AccentRole);
        const auto second(KColorUtils::mix(palette.color(AccentRole), palette.color(QPalette::Window), 0.7));
        _renderer->renderProgressBarBusyContents(painter, rect, first, second, horizontal, reverse, progress);

    } else {
        const QRegion oldClipRegion(painter->clipRegion());
        if (horizontal) {
            if (rect.width() < Metrics::ProgressBar_Thickness) {
                painter->setClipRect(rect, Qt::IntersectClip);
                if (reverse) {
                    rect.setLeft(rect.left() - Metrics::ProgressBar_Thickness + rect.width());
                } else {
                    rect.setWidth(Metrics::ProgressBar_Thickness);
                }
            }

        } else {
            if (rect.height() < Metrics::ProgressBar_Thickness) {
                painter->setClipRect(rect, Qt::IntersectClip);
                if (reverse) {
                    rect.setHeight(Metrics::ProgressBar_Thickness);
                } else {
                    rect.setTop(rect.top() - Metrics::ProgressBar_Thickness + rect.height());
                }
            }
        }

        const auto contentsColor(option->state.testFlag(QStyle::State_Selected) ? palette.color(QPalette::HighlightedText) : palette.color(AccentRole));
        _renderer->renderTrough(painter, rect, contentsColor);
        painter->setClipRegion(oldClipRegion);
    }

    return true;
}

//___________________________________________________________________________________
bool Style::drawProgressBarGrooveControl(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    const auto &palette(option->palette);
    // libadwaita's progress bar shares the slider's trough.
    _renderer->renderTrough(painter, option->rect, _renderer->alphaColor(palette.color(QPalette::WindowText), AdwaitaMetrics::TroughOverlayAlpha));
    return true;
}

//___________________________________________________________________________________
bool Style::drawProgressBarLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    // cast option and check
    const auto progressBarOption(qstyleoption_cast<const QStyleOptionProgressBar *>(option));
    if (!progressBarOption) {
        return true;
    }

    // get direction and check
    const bool horizontal(BigPrivate::isProgressBarHorizontal(progressBarOption));
    if (!horizontal) {
        return true;
    }

    // store rect and palette
    const auto &rect(option->rect);
    const auto &palette(option->palette);

    // store state and direction
    const State &state(option->state);
    const bool enabled(state & State_Enabled);

    // define text rect
    const Qt::Alignment hAlign((progressBarOption->textAlignment == Qt::AlignLeft) ? Qt::AlignHCenter : progressBarOption->textAlignment);
    const QPalette::ColorRole role(progressBarOption->state.testFlag(QStyle::State_Selected) ? QPalette::HighlightedText : QPalette::Text);
    drawItemText(painter, rect, Qt::AlignVCenter | hAlign, palette, enabled, progressBarOption->text, role);

    return true;
}

//___________________________________________________________________________________
bool Style::drawScrollBarSliderControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return true;
    }

    // copy rect and palette
    // const auto& rect( option->rect );
    const auto &palette(option->palette);
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    if (!enabled) {
        _animations->scrollBarEngine().updateState(widget, AnimationHover, false);
        _animations->scrollBarEngine().updateState(widget, AnimationFocus, false);
        return true;
    }

    // need to make it center due to the thin line separator
    QRect rect = option->rect;

    if (option->state & State_Horizontal) {
        rect.setTop(PenWidth::Frame);
    } else if (option->direction == Qt::RightToLeft) {
        rect.setRight(rect.right() - qRound(PenWidth::Frame));
    } else {
        rect.setLeft(PenWidth::Frame);
    }

    // try to understand if anywhere the widget is under mouse, not just the handle, use _animations in case of QWidget, option->styleObject in case of QML
    bool widgetMouseOver((option->state & State_MouseOver));
    if (widget) {
        widgetMouseOver = widgetMouseOver || _animations->scrollBarEngine().isHovered(widget, QStyle::SC_ScrollBarGroove);
    } else if (option->styleObject) {
        widgetMouseOver = option->styleObject->property("hover").toBool();
    }

    qreal grooveAnimationOpacity(_animations->scrollBarEngine().opacity(widget, QStyle::SC_ScrollBarGroove));
    if (grooveAnimationOpacity == AnimationData::OpacityInvalid) {
        grooveAnimationOpacity = (widgetMouseOver ? 1 : 0);
    }
    const qreal grooveProgress = qBound(0.0, grooveAnimationOpacity, 1.0);

    // define handle rect
    QRect handleRect;
    const bool horizontal(state & State_Horizontal);
    const int expandedWidth = AdwaitaMetrics::scrollBarSizes().handleWidth;
    const int restingWidth = AdwaitaMetrics::scrollBarSizes().restingHandleWidth;
    const int handleWidth = qRound(restingWidth + (expandedWidth - restingWidth) * grooveProgress);
    if (horizontal) {
        handleRect = centerRect(rect, rect.width(), handleWidth);
    } else {
        handleRect = centerRect(rect, handleWidth, rect.height());
    }

    const bool mouseOver(enabled && (state & State_MouseOver));

    // enable animation state
    const bool handleActive(sliderOption->activeSubControls & SC_ScrollBarSlider);
    _animations->scrollBarEngine().updateState(widget, AnimationHover, mouseOver && handleActive);
    _animations->scrollBarEngine().updateState(widget, AnimationFocus, state.testFlag(State_Sunken) && handleActive);

    const bool isHovered = mouseOver && handleActive;
    const bool isPressed = state.testFlag(State_Sunken) && handleActive;
    const qreal animatedHoverOpacity = _animations->scrollBarEngine().WidgetStateEngine::opacity(widget, AnimationHover);
    const qreal animatedPressedOpacity = _animations->scrollBarEngine().WidgetStateEngine::opacity(widget, AnimationFocus);
    const qreal hoverProgress = animatedHoverOpacity == AnimationData::OpacityInvalid ? (isHovered ? 1.0 : 0.0) : animatedHoverOpacity;
    const qreal pressedProgress = animatedPressedOpacity == AnimationData::OpacityInvalid ? (isPressed ? 1.0 : 0.0) : animatedPressedOpacity;
    const qreal hoverAlpha =
        AdwaitaMetrics::ScrollBarHandleAlpha + (AdwaitaMetrics::ScrollBarHandleHoverAlpha - AdwaitaMetrics::ScrollBarHandleAlpha) * hoverProgress;
    const qreal handleAlpha = hoverAlpha + (AdwaitaMetrics::ScrollBarHandlePressedAlpha - hoverAlpha) * pressedProgress;
    _renderer->renderScrollBarHandle(painter, handleRect, _renderer->alphaColor(palette.color(QPalette::WindowText), handleAlpha));
    return true;
}

//___________________________________________________________________________________
bool Style::drawShapedFrameControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto frameOpt = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (!frameOpt) {
        return false;
    }

    if (const auto card = BigPrivate::layoutCard(widget)) {
        // The layout's cards; the sidebar is the scroll area of the two.
        const bool sidebar = qobject_cast<const QAbstractScrollArea *>(widget);
        const bool replace = _renderer->hasAlphaChannel(widget->window()) && AdwaitaMetrics::windowOpacity() < 1.0;
        const QPalette::ColorGroup group = (option->state & State_Active) ? QPalette::Active : QPalette::Inactive;
        QColor fill = sidebar ? BigPrivate::sidebarFill(_toolsArea->palette().color(group, QPalette::Window)) : AdwaitaMetrics::layoutRecipe().view;
        if (replace && !sidebar) {
            fill.setAlphaF(fill.alphaF() * AdwaitaMetrics::windowOpacity());
        }
        _renderer->renderLayoutCard(painter,
                                    QRectF(option->rect.marginsRemoved(card->margins)),
                                    card->outer,
                                    fill,
                                    sidebar && AdwaitaMetrics::layoutRecipe().layers,
                                    replace);
        return true;
    }

    if (widget && widget->inherits("KCompletionBox")) {
        const auto background = option->palette.color(QPalette::Base);
        const auto outline = KColorUtils::mix(background, option->palette.color(QPalette::Text), AdwaitaMetrics::PopoverBorderAlpha);
        _renderer
            ->renderMenuFrame(painter, option->rect, background, outline, _renderer->hasAlphaChannel(widget), Qt::Edges(), AdwaitaMetrics::popoverRadius());
        return true;
    }

    switch (frameOpt->frameShape) {
    case QFrame::Box: {
        if (option->state & State_Sunken) {
            return true;
        } else {
            break;
        }
    }

    case QFrame::HLine:
    case QFrame::VLine: {
        const auto &rect(option->rect);
        const auto color(_renderer->separatorColor(option->palette));
        const bool isVertical(frameOpt->frameShape == QFrame::VLine);
        _renderer->renderSeparator(painter, rect, color, isVertical);
        return true;
    }

    case QFrame::StyledPanel: {
        if (isQtQuickControl(option) && option->styleObject->property("elementType").toString() == QLatin1String("combobox")) {
            // ComboBox popup frame
            drawFrameMenuPrimitive(option, painter, widget);
            return true;
        }

        // pixelMetric(PM_DefaultFrameWidth) contains heuristics to decide
        // when to draw a frame and return 0 when we shouldn't draw a frame.
        return pixelMetric(PM_DefaultFrameWidth, option, widget) == 0;
    }

    default:
        break;
    }

    return false;
}

// Adapted from QMacStylePrivate::drawFocusRing()
bool Style::drawFocusFrame(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const QFocusFrame *focusFrame = qobject_cast<const QFocusFrame *>(widget);
    const QWidget *targetWidget = focusFrame ? focusFrame->widget() : nullptr;
    // If we have a QFocusFrame and no target widget, don't draw anything.
    if (focusFrame && !targetWidget) {
        return true;
    }

    const int hmargin = proxy()->pixelMetric(QStyle::PM_FocusFrameHMargin, option, widget);
    const int vmargin = proxy()->pixelMetric(QStyle::PM_FocusFrameVMargin, option, widget);
    // Not using targetWidget->rect() to get this because this should still work when widget is null.
    const QRect targetWidgetRect = option->rect.adjusted(hmargin, vmargin, -hmargin, -vmargin);

    QRect innerRect = targetWidgetRect;
    QRect outerRect = option->rect;

    qreal innerRadius = AdwaitaMetrics::frameRadius();
    qreal outerRadius = innerRadius + vmargin;

    QPainterPath focusFramePath;
    focusFramePath.setFillRule(Qt::OddEvenFill);

    // If focusFrame is null, make it still possible to draw something since
    // most draw functions allow drawing something when the widget is null
    if (!focusFrame) {
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
    } else if (qobject_cast<const QLineEdit *>(targetWidget) || qobject_cast<const QTextEdit *>(targetWidget)
               || qobject_cast<const QAbstractSpinBox *>(targetWidget) || qobject_cast<const QComboBox *>(targetWidget)
               || qobject_cast<const QPushButton *>(targetWidget) || qobject_cast<const QToolButton *>(targetWidget)) {
        /* It's OK to check for QAbstractSpinBox instead of more specific classes
         * because QAbstractSpinBox handles the painting for spinboxes,
         * unlike most abstract widget classes.
         */
        innerRect.adjust(1, 1, -1, -1);
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        outerRect = innerRect.adjusted(-hmargin, -vmargin, hmargin, vmargin);
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
    } else if (auto checkBox = qobject_cast<const QCheckBox *>(targetWidget)) {
        QStyleOptionButton opt;
        opt.initFrom(checkBox);
        if (checkBox->isDown()) {
            opt.state |= QStyle::State_Sunken;
        }
        if (checkBox->isTristate()) {
            opt.state |= QStyle::State_NoChange;
        } else if (checkBox->isChecked()) {
            opt.state |= QStyle::State_On;
        } else {
            opt.state |= QStyle::State_Off;
        }
        opt.text = checkBox->text();
        opt.icon = checkBox->icon();
        opt.iconSize = checkBox->iconSize();
        innerRect = subElementRect(SE_CheckBoxIndicator, &opt, checkBox);
        innerRect.adjust(2, 2, -2, -2);
        innerRect.translate(hmargin, vmargin);
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        outerRect = innerRect.adjusted(-hmargin, -vmargin, hmargin, vmargin);
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
    } else if (auto radioButton = qobject_cast<const QRadioButton *>(targetWidget)) {
        QStyleOptionButton opt;
        opt.initFrom(radioButton);
        if (radioButton->isDown()) {
            opt.state |= QStyle::State_Sunken;
        }
        if (radioButton->isChecked()) {
            opt.state |= QStyle::State_On;
        } else {
            opt.state |= QStyle::State_Off;
        }
        opt.text = radioButton->text();
        opt.icon = radioButton->icon();
        opt.iconSize = radioButton->iconSize();
        innerRect = subElementRect(SE_RadioButtonIndicator, &opt, radioButton);
        innerRect.adjust(2, 2, -2, -2);
        innerRect.translate(hmargin, vmargin);
        innerRadius = innerRect.height() / 2.0;
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        outerRect = innerRect.adjusted(-hmargin, -vmargin, hmargin, vmargin);
        outerRadius = outerRect.height() / 2.0;
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
    } else if (auto slider = qobject_cast<const QSlider *>(targetWidget)) {
        QStyleOptionSlider opt;
        _renderer->initSliderStyleOption(slider, &opt);
        innerRect = subControlRect(CC_Slider, &opt, SC_SliderHandle, slider);
        auto outerRect = _renderer->pathForSliderHandleFocusFrame(focusFramePath, innerRect, hmargin, vmargin);
        if (_focusFrame) {
            // Workaround QFocusFrame not fully repainting outside the bounds of the targetWidget
            auto previousRect = _focusFrame->property("_lastOuterRect").value<QRectF>();
            if (previousRect != outerRect) {
                _focusFrame->update();
                _focusFrame->setProperty("_lastOuterRect", outerRect);
            }
        }
    } else if (auto dial = qobject_cast<const QDial *>(targetWidget)) {
        QStyleOptionSlider opt;
        opt.initFrom(dial);
        opt.maximum = dial->maximum();
        opt.minimum = dial->minimum();
        opt.sliderPosition = dial->sliderPosition();
        opt.sliderValue = dial->value();
        opt.singleStep = dial->singleStep();
        opt.pageStep = dial->pageStep();
        opt.upsideDown = !dial->invertedAppearance();
        opt.notchTarget = dial->notchTarget();
        opt.dialWrapping = dial->wrapping();
        if (!dial->notchesVisible()) {
            opt.subControls &= ~QStyle::SC_DialTickmarks;
            opt.tickPosition = QSlider::TicksAbove;
        } else {
            opt.tickPosition = QSlider::NoTicks;
        }
        opt.tickInterval = dial->notchSize();
        innerRect = subControlRect(CC_Dial, &opt, SC_DialHandle, dial);
        innerRect.adjust(1, 1, -1, -1);
        innerRect.translate(hmargin, vmargin);
        innerRadius = innerRect.height() / 2.0;
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        outerRect = innerRect.adjusted(-hmargin, -vmargin, hmargin, vmargin);
        outerRadius = outerRect.height() / 2.0;
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
        if (_focusFrame) {
            // Workaround QFocusFrame not fully repainting outside the bounds of the targetWidget
            auto previousRect = _focusFrame->property("_lastOuterRect").value<QRect>();
            if (previousRect != outerRect) {
                _focusFrame->update();
                _focusFrame->setProperty("_lastOuterRect", outerRect);
            }
        }
    } else if (auto groupBox = qobject_cast<const QGroupBox *>(targetWidget)) {
        QStyleOptionGroupBox opt;
        opt.initFrom(groupBox);
        opt.lineWidth = 1;
        opt.midLineWidth = 0;
        opt.textAlignment = groupBox->alignment();
        opt.subControls = QStyle::SC_GroupBoxFrame;
        if (groupBox->isCheckable()) {
            opt.subControls |= QStyle::SC_GroupBoxCheckBox;
            if (groupBox->isChecked()) {
                opt.state |= QStyle::State_On;
            } else {
                opt.state |= QStyle::State_Off;
            }
            // NOTE: we can't get the sunken state of the checkbox
        }
        opt.text = groupBox->title();
        if (!opt.text.isEmpty()) {
            opt.subControls |= QStyle::SC_GroupBoxLabel;
        }
        innerRect = subControlRect(CC_GroupBox, &opt, SC_GroupBoxCheckBox, groupBox);
        innerRect.adjust(2, 2, -2, -2);
        innerRect.translate(hmargin, vmargin);
        innerRect = visualRect(option, innerRect);
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        outerRect = innerRect.adjusted(-hmargin, -vmargin, hmargin, vmargin);
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
    } else {
        focusFramePath.addRoundedRect(innerRect, innerRadius, innerRadius);
        focusFramePath.addRoundedRect(outerRect, outerRadius, outerRadius);
    }

    auto outerColor = _renderer->alphaColor(_renderer->focusColor(option->palette), 1.0);

    painter->setRenderHint(QPainter::Antialiasing);
    painter->fillPath(focusFramePath, outerColor);
    return true;
}

//___________________________________________________________________________________
bool Style::drawRubberBandControl(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);

    const auto &palette(option->palette);
    const auto outline = palette.color(AccentRole);
    auto background = palette.color(AccentRole);
    background.setAlphaF(0.20);

    QPen pen(outline);
    if (AdwaitaMetrics::frameRadius() < 0.4)
        pen.setJoinStyle(Qt::MiterJoin); // make low corner radii as sharp as possible

    painter->setPen(pen);
    painter->setBrush(background);
    const qreal radius = 0;
    painter->drawRoundedRect(_renderer->strokedRect(option->rect), radius, radius);

    painter->restore();
    return true;
}

//___________________________________________________________________________________
bool Style::drawHeaderSectionControl(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    const auto &rect(option->rect);
    const auto &palette(option->palette);

    const auto headerOption(qstyleoption_cast<const QStyleOptionHeader *>(option));
    if (!headerOption) {
        return true;
    }

    painter->fillRect(rect, palette.brush(QPalette::Base));
    return true;
}

//___________________________________________________________________________________
bool Style::drawHeaderEmptyAreaControl(const QStyleOption *option, QPainter *painter, const QWidget *) const
{
    // use the same background as in drawHeaderPrimitive
    const auto &rect(option->rect);
    auto palette(option->palette);

    painter->fillRect(rect, palette.brush(QPalette::Base));
    return true;
}

//___________________________________________________________________________________
void Style::tabLayout(const QStyleOptionTab *option, const QWidget *widget, QRect *textRect, QRect *iconRect, bool isExpanding) const
{
    Q_ASSERT(textRect);
    Q_ASSERT(iconRect);

    QRect contentsRect(option->rect);
    const bool verticalTabs(isVerticalTab(option));
    if (verticalTabs) {
        contentsRect.setRect(0, 0, contentsRect.height(), contentsRect.width());
    }

    int verticalShift = pixelMetric(PM_TabBarTabShiftVertical, option, widget);
    const int horizontalShift = pixelMetric(PM_TabBarTabShiftHorizontal, option, widget);
    const int horizontalPadding = pixelMetric(PM_TabBarTabHSpace, option, widget) / 2;
    const int verticalPadding = pixelMetric(PM_TabBarTabVSpace, option, widget) / 2;
    if (option->shape == QTabBar::RoundedSouth || option->shape == QTabBar::TriangularSouth) {
        verticalShift = -verticalShift;
    }
    contentsRect.adjust(horizontalPadding, verticalShift - verticalPadding, horizontalShift - horizontalPadding, verticalPadding);
    if (option->state & State_Selected) {
        contentsRect.setTop(contentsRect.top() - verticalShift);
        contentsRect.setRight(contentsRect.right() - horizontalShift);
    }

    if (!option->leftButtonSize.isEmpty()) {
        contentsRect.setLeft(contentsRect.left() + AdwaitaMetrics::TabPadding
                             + (verticalTabs ? option->leftButtonSize.height() : option->leftButtonSize.width()));
    }
    if (!option->rightButtonSize.isEmpty()) {
        contentsRect.setRight(contentsRect.right() - AdwaitaMetrics::TabPadding
                              - (verticalTabs ? option->rightButtonSize.height() : option->rightButtonSize.width()));
    }

    if (!option->icon.isNull()) {
        QSize iconSize(option->iconSize);
        if (!iconSize.isValid()) {
            const int iconExtent = pixelMetric(PM_SmallIconSize, option, widget);
            iconSize = QSize(iconExtent, iconExtent);
        }
        QSize actualIconSize(option->icon.actualSize(iconSize,
                                                     option->state & State_Enabled ? QIcon::Normal : QIcon::Disabled,
                                                     option->state & State_Selected ? QIcon::On : QIcon::Off));
        actualIconSize = actualIconSize.boundedTo(iconSize);

        const int horizontalOffset = (iconSize.width() - actualIconSize.width()) / 2;
        if (option->text.isEmpty() && option->documentMode && isExpanding) {
            *iconRect = QRect(contentsRect.center().x() - actualIconSize.width() / 2,
                              contentsRect.center().y() - actualIconSize.height() / 2,
                              actualIconSize.width(),
                              actualIconSize.height());
        } else {
            *iconRect = QRect(contentsRect.left() + horizontalOffset,
                              contentsRect.center().y() - actualIconSize.height() / 2,
                              actualIconSize.width(),
                              actualIconSize.height());
        }
        if (!verticalTabs) {
            *iconRect = QStyle::visualRect(option->direction, option->rect, *iconRect);
            iconRect->translate(0, AdwaitaMetrics::TabIconOpticalOffset);
        }
        contentsRect.setLeft(contentsRect.left() + actualIconSize.width() + AdwaitaMetrics::TabIconTextSpacing);
    }

    if (!verticalTabs) {
        contentsRect = QStyle::visualRect(option->direction, option->rect, contentsRect);
    }
    *textRect = contentsRect;
}

//___________________________________________________________________________________
bool Style::drawTabBarTabLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
        const auto tabOption(qstyleoption_cast<const QStyleOptionTab *>(option));
        if (!tabOption) {
            return true;
        }

        QStyleOptionTab tab(*tabOption);
        tab.state &= ~State_HasFocus;
        QRect textRect(tab.rect);
        QRect iconRect;
        const bool verticalTabs(isVerticalTab(&tab));

        painter->save();
        if (verticalTabs) {
            int newX;
            int newY;
            int rotation;
            if (tab.shape == QTabBar::RoundedEast || tab.shape == QTabBar::TriangularEast) {
                newX = tab.rect.width() + tab.rect.x();
                newY = tab.rect.y();
                rotation = 90;
            } else {
                newX = tab.rect.x();
                newY = tab.rect.y() + tab.rect.height();
                rotation = -90;
            }
            QTransform transform(QTransform::fromTranslate(newX, newY));
            transform.rotate(rotation);
            painter->setTransform(transform, true);
        }

        const auto tabBar(qobject_cast<const QTabBar *>(widget));
        tabLayout(&tab, widget, &textRect, &iconRect, tabBar && tabBar->expanding());
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        if (tab.position != QStyleOptionTab::TabPosition::Moving) {
            textRect = proxy()->subElementRect(SE_TabBarTabText, &tab, widget);
        }
#endif

        if (!tab.icon.isNull()) {
            QSize requestedIconSize(tab.iconSize);
            if (!requestedIconSize.isValid()) {
                const int iconExtent = pixelMetric(PM_SmallIconSize, &tab, widget);
                requestedIconSize = QSize(iconExtent, iconExtent);
            }
            const QPixmap icon(tab.icon.pixmap(requestedIconSize,
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                                               _renderer->devicePixelRatio(painter),
#endif
                                               tab.state & State_Enabled ? QIcon::Normal : QIcon::Disabled,
                                               tab.state & State_Selected ? QIcon::On : QIcon::Off));
            painter->drawPixmap(iconRect.topLeft(), icon);
        }

        int alignment = Qt::AlignCenter | Qt::TextShowMnemonic;
        if (!proxy()->styleHint(SH_UnderlineShortcut, &tab, widget)) {
            alignment |= Qt::TextHideMnemonic;
        }
        proxy()->drawItemText(painter,
                              textRect,
                              alignment,
                              tab.palette,
                              tab.state & State_Enabled,
                              tab.text,
                              widget ? widget->foregroundRole() : QPalette::WindowText);
        painter->restore();
        return true;
}

//___________________________________________________________________________________
bool Style::drawTabBarTabShapeControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const auto tabOption(qstyleoption_cast<const QStyleOptionTab *>(option));
    if (!tabOption) {
        return true;
    }

    // palette and state
    const bool enabled = option->state & State_Enabled;
    const bool activeFocus = option->state & State_HasFocus;
    const bool visualFocus =
        widget ? activeFocus && widget->property(TabVisualFocusProperty).toBool() : activeFocus && (option->state & QStyle::State_KeyboardFocusChange);
    const bool hovered = option->state & State_MouseOver;
    const bool down = option->state & State_Sunken;
    const bool selected = option->state & State_Selected;
    const bool north = tabOption->shape == QTabBar::RoundedNorth || tabOption->shape == QTabBar::TriangularNorth;
    const bool south = tabOption->shape == QTabBar::RoundedSouth || tabOption->shape == QTabBar::TriangularSouth;

    // check if tab is being dragged
    const bool isDragged(widget && selected && painter->device() != widget);
    const bool isLocked(widget && _tabBarData->isLocked(widget));

    // store rect
    auto rect(option->rect);

    const auto tabBar = qobject_cast<const QTabBar *>(widget);
    const bool documentMode = tabBar && tabBar->documentMode();
    const bool isQtQuickControl(this->isQtQuickControl(option));
    const QObject *animationTarget = isQtQuickControl ? option->styleObject : static_cast<const QObject *>(widget);
    const int backgroundDuration = documentMode ? qRound(_animations->tabBarEngine().duration() * AdwaitaMetrics::DocumentTabAnimationDurationRatio)
                                                : _animations->tabBarEngine().duration();
    _animations->tabBarEngine().setWidgetDuration(animationTarget, AnimationHover, backgroundDuration);
    _animations->tabBarEngine().setWidgetDuration(animationTarget, AnimationPressed, backgroundDuration);

    // update background and focus animation states
    _animations->tabBarEngine().updateState(animationTarget, rect.topLeft(), AnimationHover, hovered && enabled);
    _animations->tabBarEngine().updateState(animationTarget, rect.topLeft(), AnimationPressed, down && enabled);
    _animations->tabBarEngine().updateState(animationTarget, rect.topLeft(), AnimationFocus, visualFocus && selected && enabled);
    const qreal hoverAnimation = _animations->tabBarEngine().opacity(animationTarget, rect.topLeft(), AnimationHover);
    const qreal pressedAnimation = _animations->tabBarEngine().opacity(animationTarget, rect.topLeft(), AnimationPressed);
    const qreal focusAnimation = _animations->tabBarEngine().opacity(animationTarget, rect.topLeft(), AnimationFocus);

    // lock state
    if (selected && widget && isDragged) {
        _tabBarData->lock(widget);
    } else if (widget && selected && _tabBarData->isLocked(widget)) {
        _tabBarData->release();
    }

    // tab position
    const QStyleOptionTab::TabPosition &position = tabOption->position;
    const bool isSingle(position == QStyleOptionTab::OnlyOneTab);
    bool isFirst(isSingle || position == QStyleOptionTab::Beginning);
    bool isLast(isSingle || position == QStyleOptionTab::End);
    bool isLeftOfSelected(!isLocked && tabOption->selectedPosition == QStyleOptionTab::NextIsSelected);
    bool isRightOfSelected(!isLocked && tabOption->selectedPosition == QStyleOptionTab::PreviousIsSelected);

    // true if widget is aligned to the frame
    // need to check for 'isRightOfSelected' because for some reason the isFirst flag is set when active tab is being moved
    isFirst &= !isRightOfSelected;
    isLast &= !isLeftOfSelected;

    // swap state based on reverse layout, so that they become layout independent
    const bool reverseLayout(option->direction == Qt::RightToLeft);
    const bool verticalTabs(isVerticalTab(tabOption));
    if (reverseLayout && !verticalTabs) {
        qSwap(isFirst, isLast);
        qSwap(isLeftOfSelected, isRightOfSelected);
    }

    // overlap
    // for QtQuickControls, overlap is already accounted for in the option. Unlike in the qwidget case
    const int overlap = isQtQuickControl ? 0 : Metrics::TabBar_TabOverlap;

    // adjust rect and define corners based on tabbar orientation
    Corners corners;
    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        if (selected) {
            corners = CornersTop;
        } else {
            if (isFirst) {
                corners |= CornerTopLeft;
            }
            if (isLast) {
                corners |= CornerTopRight;
            }
            if (isRightOfSelected) {
                rect.adjust(-AdwaitaMetrics::frameRadius(), 0, 0, 0);
            }
            if (isLeftOfSelected) {
                rect.adjust(0, 0, AdwaitaMetrics::frameRadius(), 0);
            } else if (!isLast) {
                rect.adjust(0, 0, overlap, 0);
            }
        }
        break;

    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        if (selected) {
            corners = CornersBottom;
        } else {
            if (isFirst) {
                corners |= CornerBottomLeft;
            }
            if (isLast) {
                corners |= CornerBottomRight;
            }
            if (isRightOfSelected) {
                rect.adjust(-AdwaitaMetrics::frameRadius(), 0, 0, 0);
            }
            if (isLeftOfSelected) {
                rect.adjust(0, 0, AdwaitaMetrics::frameRadius(), 0);
            } else if (!isLast) {
                rect.adjust(0, 0, overlap, 0);
            }
        }
        break;

    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        if (selected) {
            corners = CornersLeft;
        } else {
            if (isFirst) {
                corners |= CornerTopLeft;
            }
            if (isLast) {
                corners |= CornerBottomLeft;
            }
            if (isRightOfSelected) {
                rect.adjust(0, -AdwaitaMetrics::frameRadius(), 0, 0);
            }
            if (isLeftOfSelected) {
                rect.adjust(0, 0, 0, AdwaitaMetrics::frameRadius());
            } else if (!isLast) {
                rect.adjust(0, 0, 0, overlap);
            }
        }
        break;

    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        if (selected) {
            corners = CornersRight;
        } else {
            if (isFirst) {
                corners |= CornerTopRight;
            }
            if (isLast) {
                corners |= CornerBottomRight;
            }
            if (isRightOfSelected) {
                rect.adjust(0, -AdwaitaMetrics::frameRadius(), 0, 0);
            }
            if (isLeftOfSelected) {
                rect.adjust(0, 0, 0, AdwaitaMetrics::frameRadius());
            } else if (!isLast) {
                rect.adjust(0, 0, 0, overlap);
            }
        }
        break;

    default:
        break;
    }
    switch (tabOption->shape) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        rect.adjust(0, 0, 0, 1);
        break;
    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        rect.adjust(0, 0, 0, -1);
        break;
    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        rect.adjust(0, 0, 1, 0);
        break;
    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        rect.adjust(0, 0, -1, 0);
        break;
    }

    TabState stateProperties;
    stateProperties.enabled = enabled;
    stateProperties.visualFocus = visualFocus;
    stateProperties.hovered = hovered;
    stateProperties.down = down;
    stateProperties.selected = selected;
    stateProperties.documentMode = documentMode;
    stateProperties.north = north;
    stateProperties.south = south;
    stateProperties.isFirst = isFirst;
    stateProperties.isRightOfSelected = isRightOfSelected;
    stateProperties.reverseLayout = reverseLayout;
    if (!documentMode) {
        corners = AllCorners;
    }
    const auto renderRect = option->rect.adjusted(2, 2, -2, -2);
    _renderer->renderTabBarTab(painter, renderRect, option->palette, stateProperties, corners, hoverAnimation, pressedAnimation, focusAnimation);

    return true;
}

//___________________________________________________________________________________
bool Style::drawToolBoxTabLabelControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // rendering is similar to drawPushButtonLabelControl
    // cast option and check
    const auto toolBoxOption(qstyleoption_cast<const QStyleOptionToolBox *>(option));
    if (!toolBoxOption) {
        return true;
    }

    // copy palette
    const auto &palette(option->palette);

    const State &state(option->state);
    const bool enabled(state & State_Enabled);

    const bool selected(state & State_Selected);
    const bool mouseOver(enabled && (state & State_MouseOver));
    auto contentsRect = subElementRect(SE_ToolBoxTabContents, option, widget);
    auto arrowRect = QRect(contentsRect.left(),
                           contentsRect.center().y() - AdwaitaMetrics::DisclosureArrowSize / 2,
                           AdwaitaMetrics::DisclosureArrowSize,
                           AdwaitaMetrics::DisclosureArrowSize);
    arrowRect = visualRect(option, arrowRect);
    auto arrowColor = palette.color(QPalette::WindowText);
    arrowColor.setAlphaF((mouseOver ? 1.0 : AdwaitaMetrics::TreeExpanderOpacity) * (enabled ? 1.0 : AdwaitaMetrics::DisabledOpacity));
    const auto closedOrientation = option->direction == Qt::RightToLeft ? ArrowLeft : ArrowRight;
    _renderer->renderDisclosureArrow(painter, arrowRect, arrowColor, selected ? ArrowDown : closedOrientation);

    contentsRect.adjust(AdwaitaMetrics::DisclosureArrowSize + Metrics::ToolBox_TabItemSpacing, 0, 0, 0);
    if (!toolBoxOption->icon.isNull()) {
        const int iconSize = pixelMetric(QStyle::PM_SmallIconSize, option, widget);
        auto iconRect = QRect(contentsRect.left(), contentsRect.center().y() - iconSize / 2, iconSize, iconSize);
        iconRect = visualRect(option, iconRect);
        const auto mode = enabled ? QIcon::Normal : QIcon::Disabled;
        const qreal dpr = _renderer->devicePixelRatio(painter);
        const auto pixmap = _renderer->coloredIcon(toolBoxOption->icon, palette, iconRect.size(), dpr, mode);
        drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);
        contentsRect.adjust(iconSize + Metrics::ToolBox_TabItemSpacing, 0, 0, 0);
    }
    const auto textRect = visualRect(option, contentsRect);
    drawItemText(painter, textRect, _mnemonics->textFlags() | Qt::AlignLeading | Qt::AlignVCenter, palette, enabled, toolBoxOption->text, QPalette::WindowText);
    return true;
}

//___________________________________________________________________________________
bool Style::drawToolBoxTabShapeControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto toolBoxOption(qstyleoption_cast<const QStyleOptionToolBox *>(option));
    if (!toolBoxOption) {
        return true;
    }

    // copy rect and palette
    const auto &rect(option->rect);
    const auto tabRect(toolBoxTabContentsRect(option));

    /*
     * important: option returns the wrong palette.
     * we use the widget palette instead, when set
     */
    const auto &palette(widget ? widget->palette() : option->palette);

    const auto paintWidget = dynamic_cast<const QWidget *>(painter->device());
    const auto tabButton = qobject_cast<const QAbstractButton *>(paintWidget);
    const QObject *animationTarget = tabButton ? static_cast<const QObject *>(tabButton) : static_cast<const QObject *>(widget);
    const bool activeFocus = option->state & State_HasFocus;
    const bool visualFocus =
        tabButton ? activeFocus && tabButton->property(ButtonVisualFocusProperty).toBool() : activeFocus && option->state & State_KeyboardFocusChange;
    if (animationTarget) {
        _animations->widgetStateEngine().updateVisualFocus(animationTarget, visualFocus);
    }
    const qreal focusAnimation = animationTarget ? _animations->widgetStateEngine().visualFocusOpacity(animationTarget) : AnimationData::OpacityInvalid;
    const qreal focusProgress = focusAnimation == AnimationData::OpacityInvalid ? (visualFocus ? 1.0 : 0.0) : focusAnimation;
    _renderer->renderFocusRing(painter, rect, palette, focusProgress, AdwaitaMetrics::DisclosureRadius);
    return true;

    // update animation state
    /*
     * the proper widget ( the toolbox tab ) is not passed as argument by Qt.
     * What is passed is the toolbox directly. To implement animations properly,
     *the painter->device() is used instead
     */

}

//___________________________________________________________________________________
bool Style::drawDockWidgetTitleControl(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto dockWidgetOption = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
    if (!dockWidgetOption) {
        return true;
    }

    const auto &palette(option->palette);
    const auto &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool reverseLayout(option->direction == Qt::RightToLeft);
    painter->save();
    auto titleFont = painter->font();
    titleFont = withWeight(titleFont, QFont::Bold);
    painter->setFont(titleFont);

    // cast to v2 to check vertical bar
    const bool verticalTitleBar(dockWidgetOption->verticalTitleBar);

    const auto buttonRect(subElementRect(dockWidgetOption->floatable ? SE_DockWidgetFloatButton : SE_DockWidgetCloseButton, option, widget));

    // get rectangle and adjust to properly accounts for buttons
    auto rect(insideMargin(dockWidgetOption->rect, Metrics::Frame_FrameWidth));
    if (verticalTitleBar) {
        if (buttonRect.isValid()) {
            rect.setTop(buttonRect.bottom() + 1);
        }

    } else if (reverseLayout) {
        if (buttonRect.isValid()) {
            rect.setLeft(buttonRect.right() + 1);
        }
        rect.adjust(0, 0, -4, 0);

    } else {
        if (buttonRect.isValid()) {
            rect.setRight(buttonRect.left() - 1);
        }
        rect.adjust(4, 0, 0, 0);
    }

    if (!verticalTitleBar) {
        auto rect(option->rect);
        rect.setY(rect.height() - 1);
        rect.setHeight(1);
        auto separatorPalette = option->palette;
        separatorPalette.setCurrentColorGroup(QPalette::Active);
        const auto color =
            KColorUtils::mix(separatorPalette.color(QPalette::Window), separatorPalette.color(QPalette::WindowText), AdwaitaMetrics::BorderAlpha);
        _renderer->renderSeparator(painter, rect, color, false);
    }

    QString title(dockWidgetOption->title);
    int titleWidth = dockWidgetOption->fontMetrics.size(_mnemonics->textFlags(), title).width();
    int width = verticalTitleBar ? rect.height() : rect.width();
    if (width < titleWidth) {
        title = dockWidgetOption->fontMetrics.elidedText(title, Qt::ElideRight, width, Qt::TextShowMnemonic);
    }

    if (verticalTitleBar) {
        QSize size = rect.size();
        size.transpose();
        rect.setSize(size);

        painter->save();
        painter->translate(rect.left(), rect.top() + rect.width());
        painter->rotate(-90);
        painter->translate(-rect.left(), -rect.top());
        drawItemText(painter, rect, Qt::AlignLeft | Qt::AlignVCenter | _mnemonics->textFlags(), palette, enabled, title, QPalette::WindowText);
        painter->restore();

    } else {
        drawItemText(painter, rect, Qt::AlignLeft | Qt::AlignVCenter | _mnemonics->textFlags(), palette, enabled, title, QPalette::WindowText);
    }

    painter->restore();
    return true;
}

//______________________________________________________________
bool Style::drawSplitterControl(const QStyleOption *option, QPainter *painter, [[maybe_unused]] const QWidget *widget) const
{
    const auto color =
        KColorUtils::mix(option->palette.color(QPalette::Window), option->palette.color(QPalette::WindowText), AdwaitaMetrics::SplitterSeparatorAlpha);
    painter->setBrush(color);
    painter->setPen(Qt::NoPen);
    painter->drawRect(option->rect);
    return true;
}

//______________________________________________________________
bool Style::drawGroupBoxComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto groupBoxOption = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
    if (!groupBoxOption) {
        return true;
    }

    // Text for label
    const QFont font = BigPrivate::groupBoxTitleFont(groupBoxOption, widget);
    const QFontMetrics fontMetrics(font);

    // Copied from QCommonStyle but change the font of the title
    // Draw frame
    QRect textRect = subControlRect(CC_GroupBox, option, SC_GroupBoxLabel, widget);
    QRect checkBoxRect = subControlRect(CC_GroupBox, option, SC_GroupBoxCheckBox, widget);
    if (groupBoxOption->subControls & QStyle::SC_GroupBoxFrame) {
        QStyleOptionFrame frame;
        frame.QStyleOption::operator=(*groupBoxOption);
        frame.features = groupBoxOption->features;
        frame.lineWidth = groupBoxOption->lineWidth;
        frame.midLineWidth = groupBoxOption->midLineWidth;
        frame.rect = subControlRect(CC_GroupBox, option, SC_GroupBoxFrame, widget);
        BigPrivate::PainterStateSaver pss(painter);
        QRegion region(groupBoxOption->rect);
        if (!groupBoxOption->text.isEmpty()) {
            bool ltr = groupBoxOption->direction == Qt::LeftToRight;
            QRect finalRect;
            if (groupBoxOption->subControls & QStyle::SC_GroupBoxCheckBox) {
                finalRect = checkBoxRect.united(textRect);
                finalRect.adjust(ltr ? -Metrics::GroupBox_TitleMarginWidth : 0, 0, ltr ? 0 : Metrics::GroupBox_TitleMarginWidth, 0);
            } else {
                finalRect = textRect;
            }
            region -= finalRect;
        }
        painter->setClipRegion(region);
        drawPrimitive(PE_FrameGroupBox, &frame, painter, widget);
    }

    // Draw title
    if ((groupBoxOption->subControls & QStyle::SC_GroupBoxLabel) && !groupBoxOption->text.isEmpty()) {
        BigPrivate::PainterStateSaver painterStateSaver(painter);

        painter->setFont(font);

        QColor textColor = groupBoxOption->textColor;
        if (textColor.isValid())
            painter->setPen(textColor);
        int alignment = int(groupBoxOption->textAlignment);
        if (!styleHint(QStyle::SH_UnderlineShortcut, option, widget))
            alignment |= Qt::TextHideMnemonic;

        drawItemText(painter,
                     textRect,
                     Qt::TextShowMnemonic | Qt::AlignHCenter | alignment,
                     groupBoxOption->palette,
                     groupBoxOption->state & State_Enabled,
                     groupBoxOption->text,
                     textColor.isValid() ? QPalette::NoRole : QPalette::WindowText);

        if (groupBoxOption->state & State_HasFocus) {
            QStyleOptionFocusRect fropt;
            fropt.QStyleOption::operator=(*groupBoxOption);
            fropt.rect = textRect;
            drawPrimitive(PE_FrameFocusRect, &fropt, painter, widget);
        }
    }

    // Draw checkbox
    if (groupBoxOption->subControls & SC_GroupBoxCheckBox) {
        QStyleOptionButton box;
        box.QStyleOption::operator=(*groupBoxOption);
        box.rect = checkBoxRect;
        drawPrimitive(PE_IndicatorCheckBox, &box, painter, widget);
    }

    if (groupBoxOption->subControls & SC_GroupBoxCheckBox) {
        const QObject *animationTarget = widget ? static_cast<const QObject *>(widget) : option->styleObject;
        const bool enabled = option->state & State_Enabled;
        const bool activeFocus = option->state & State_HasFocus;
        const bool visualFocus =
            widget ? activeFocus && widget->property(GroupBoxVisualFocusProperty).toBool() : activeFocus && option->state & State_KeyboardFocusChange;
        _animations->widgetStateEngine().updateVisualFocus(animationTarget, visualFocus && enabled);
        const qreal animatedFocusOpacity = _animations->widgetStateEngine().visualFocusOpacity(animationTarget);
        const qreal focusOpacity = animatedFocusOpacity == AnimationData::OpacityInvalid ? (visualFocus && enabled ? 1.0 : 0.0) : animatedFocusOpacity;
        const QRect focusRect = checkBoxRect.united(textRect).adjusted(-3, -3, 3, 3);
        _renderer->renderFocusRing(painter, focusRect, groupBoxOption->palette, focusOpacity, AdwaitaMetrics::checkBoxRadius() + 3);
        return true;
    }

    // do nothing if either label is not selected or groupbox is empty
    if (!(option->subControls & QStyle::SC_GroupBoxLabel) || groupBoxOption->text.isEmpty()) {
        return true;
    }

    // store palette and rect
    const auto &palette(option->palette);

    // check focus state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool hasFocus(enabled && (option->state & State_HasFocus));
    if (!hasFocus) {
        return true;
    }

    // alignment
    const int textFlags(groupBoxOption->textAlignment | _mnemonics->textFlags());

    // update animation state
    _animations->widgetStateEngine().updateState(widget, AnimationFocus, hasFocus);
    const bool isFocusAnimated(_animations->widgetStateEngine().isAnimated(widget, AnimationFocus));
    const qreal opacity(_animations->widgetStateEngine().opacity(widget, AnimationFocus));

    // get relevant rect
    textRect = fontMetrics.boundingRect(textRect, textFlags, groupBoxOption->text);

    // focus color
    QColor focusColor;
    if (isFocusAnimated) {
        focusColor = _renderer->alphaColor(_renderer->focusColor(palette), opacity);
    } else if (hasFocus) {
        focusColor = _renderer->focusColor(palette);
    }

    // render focus
    _renderer->renderFocusLine(painter, textRect, focusColor);

    return true;
}

//______________________________________________________________
bool Style::drawToolButtonComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto toolButtonOption(qstyleoption_cast<const QStyleOptionToolButton *>(option));
    if (!toolButtonOption) {
        return true;
    }

    // need to alter palette for focused buttons
    const bool enabled = option->state & QStyle::State_Enabled;
    const bool activeFocus = option->state & QStyle::State_HasFocus;
    const bool hovered = option->state & QStyle::State_MouseOver;
    bool flat = option->state & QStyle::State_AutoRaise;

    // update animation state
    // mouse over takes precedence over focus
    _animations->widgetStateEngine().updateState(widget, AnimationHover, hovered && enabled);
    _animations->widgetStateEngine().updateState(widget, AnimationFocus, activeFocus && !hovered && enabled);

    // detect buttons in tabbar, for which special rendering is needed
    const bool inTabBar(widget && qobject_cast<const QTabBar *>(widget->parentWidget()));

    // copy option and alter palette
    QStyleOptionToolButton copy(*toolButtonOption);
    const bool isDockWidgetTitleButton(widget && widget->inherits("QDockWidgetTitleButton"));

    const auto menuStyle = BigPrivate::toolButtonMenuArrowStyle(option);

    const auto buttonRect(subControlRect(CC_ToolButton, option, SC_ToolButton, widget));
    const auto menuRect(subControlRect(CC_ToolButton, option, SC_ToolButtonMenu, widget));

    if (isDockWidgetTitleButton) {
        const bool isHovered = enabled && (toolButtonOption->state & State_MouseOver);
        const bool isPressed = enabled && (toolButtonOption->state & State_Sunken);
        _animations->widgetStateEngine().updateState(widget, AnimationHover, isHovered);
        _animations->widgetStateEngine().updateState(widget, AnimationFocus, isPressed);
        const qreal animatedHoverOpacity = _animations->widgetStateEngine().opacity(widget, AnimationHover);
        const qreal animatedPressedOpacity = _animations->widgetStateEngine().opacity(widget, AnimationFocus);
        const qreal hoverOpacity = !enabled ? 0.0 : animatedHoverOpacity == AnimationData::OpacityInvalid ? (isHovered ? 1.0 : 0.0) : animatedHoverOpacity;
        const qreal pressedOpacity = !enabled                         ? 0.0
            : animatedPressedOpacity == AnimationData::OpacityInvalid ? (isPressed ? 1.0 : 0.0)
                                                                      : animatedPressedOpacity;
        const qreal hoverMix = AdwaitaMetrics::ButtonFillMix + (AdwaitaMetrics::ButtonHoverMix - AdwaitaMetrics::ButtonFillMix) * hoverOpacity;
        const qreal fillMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedOpacity;
        const auto fill = KColorUtils::mix(toolButtonOption->palette.color(QPalette::Button), toolButtonOption->palette.color(QPalette::ButtonText), fillMix);
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawEllipse(QRectF(buttonRect));
    }

    // frame
    if ((toolButtonOption->subControls & SC_ToolButton) && !(isDockWidgetTitleButton)) {
        if (!flat) {
            copy.rect = buttonRect;
        }
        if (inTabBar) {
            drawTabBarPanelButtonToolPrimitive(&copy, painter, widget);
        } else {
            drawPrimitive(PE_PanelButtonTool, &copy, painter, widget);
        }
    }

    // arrow
    if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::SubControl) {
        copy.rect = menuRect;
        drawPrimitive(PE_IndicatorButtonDropDown, &copy, painter, widget);

        copy.state &= ~State_MouseOver;
        copy.state &= ~State_Sunken;
        copy.state &= ~State_On;
        drawPrimitive(PE_IndicatorArrowDown, &copy, painter, widget);

    } else if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineSmall || menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineLarge) {
        copy.rect = menuRect;
        copy.state &= ~State_MouseOver;
        copy.state &= ~State_Sunken;
        copy.state &= ~State_On;

        if (menuStyle == BigPrivate::ToolButtonMenuArrowStyle::InlineSmall) {
            BigPrivate::PainterStateSaver painterState(painter);
            painter->setOpacity(painter->opacity() * AdwaitaMetrics::ToolButtonInlineArrowOpacity);
            drawIndicatorArrowPrimitive(ArrowDown, &copy, painter, widget);
        } else {
            if (option->direction == Qt::RightToLeft) {
                copy.rect.translate(Metrics::Button_ItemSpacing, 0);
            } else {
                copy.rect.translate(-Metrics::Button_ItemSpacing, 0);
            }
            drawIndicatorArrowPrimitive(ArrowDown, &copy, painter, widget);
        }
    }

    // contents
    {
        // restore state
        copy.state = option->state;

        // define contents rect
        auto contentsRect(buttonRect);

        // detect dock widget title button
        // for dockwidget title buttons, do not take out margins, so that the icons do not get scaled down
        if (isDockWidgetTitleButton) {
            // cast to abstract button
            // adjust state to have correct icon rendered
            const auto button(qobject_cast<const QAbstractButton *>(widget));
            if (button->isChecked() || button->isDown()) {
                copy.state |= State_On;
            }
        }

        copy.rect = contentsRect;

        // render
        drawControl(CE_ToolButtonLabel, &copy, painter, widget);
    }

    return true;
}

//______________________________________________________________
bool Style::drawComboBoxComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // state
    bool enabled = option->state & QStyle::State_Enabled;
    bool activeFocus = option->state & QStyle::State_HasFocus;
    bool visualFocus = BigPrivate::buttonHasVisualFocus(widget,
                                                        activeFocus && option->state & QStyle::State_KeyboardFocusChange
                                                            && (widget == nullptr || widget->focusProxy() == nullptr));
    bool hovered = option->state & QStyle::State_MouseOver;
    // Only true if the arrow (SC_ComboBoxArrow) is pressed
    bool down = option->state & QStyle::State_Sunken;
    // Only true if the background (QComboBoxPrivateContainer) is pressed
    bool checked = option->state & QStyle::State_On;
    bool flat = false;
    bool editable = false;

    // cast option and check
    const auto comboBoxOption = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (comboBoxOption) {
        flat = !comboBoxOption->frame;
        editable = comboBoxOption->editable;
    }

    // frame
    if (option->subControls & SC_ComboBoxFrame) {
        if (editable) {
            flat |= (option->rect.height() <= 2 * Metrics::Frame_FrameWidth + Metrics::MenuButton_IndicatorWidth);
            if (flat) {
                const auto &background = option->palette.color(QPalette::Base);
                painter->setBrush(background);
                painter->setPen(Qt::NoPen);
                painter->drawRect(option->rect);
            } else {
                drawPrimitive(PE_FrameLineEdit, option, painter, widget);
            }
        } else {
            // NOTE: Using focus animation for bg down because the pressed animation only works on press when enabled for buttons and not on release.
            _animations->widgetStateEngine().updateState(widget, AnimationFocus, (down || checked) && enabled);
            // NOTE: Using hover animation for all pointer-state pen animations to prevent flickering when closing the menu.
            _animations->widgetStateEngine().updateState(widget, AnimationHover, (hovered || down || checked) && enabled);
            qreal bgAnimation = _animations->widgetStateEngine().opacity(widget, AnimationFocus);
            qreal penAnimation = _animations->widgetStateEngine().opacity(widget, AnimationHover);
            _animations->widgetStateEngine().updateVisualFocus(widget, visualFocus && enabled);
            const qreal focusAnimation = _animations->widgetStateEngine().visualFocusOpacity(widget);

            ButtonFrameState stateProperties;
            stateProperties.enabled = enabled;
            stateProperties.visualFocus = visualFocus;
            stateProperties.hovered = hovered;
            // See notes for down and checked above.
            stateProperties.down = down || checked;
            stateProperties.flat = flat;
            stateProperties.isActiveWindow = widget ? widget->isActiveWindow() : true;

            const auto framePalette = BigPrivate::buttonFramePalette(option, widget);
            _renderer->renderButtonFrame(painter, option->rect, framePalette, stateProperties, bgAnimation, penAnimation, focusAnimation);
        }
    }

    // arrow
    if (option->subControls & SC_ComboBoxArrow) {
        // detect empty comboboxes, different procedure between QWidgets and QQuickItems
        bool empty = true;
        if (isQtQuickControl(option)) {
            bool ok;
            const int count = option->styleObject->property("count").toInt(&ok);
            empty = !ok || count <= 0;
        } else {
            const auto comboBox = qobject_cast<const QComboBox *>(widget);
            empty = comboBox && !comboBox->count();
        }

        // arrow color
        QColor arrowColor;
        if (editable) {
            if (empty || !enabled) {
                arrowColor = option->palette.color(QPalette::Disabled, QPalette::Text);
            } else {
                // check animation state
                const bool subControlHover(enabled && hovered && option->activeSubControls & SC_ComboBoxArrow);
                _animations->comboBoxEngine().updateState(widget, AnimationHover, subControlHover);

                const bool animated(enabled && _animations->comboBoxEngine().isAnimated(widget, AnimationHover));
                const qreal opacity(_animations->comboBoxEngine().opacity(widget, AnimationHover));

                // color
                const auto normal(_renderer->arrowColor(option->palette, QPalette::WindowText));
                const auto hover(_renderer->hoverColor(option->palette));

                if (animated) {
                    arrowColor = KColorUtils::mix(normal, hover, opacity);
                } else if (subControlHover) {
                    arrowColor = hover;
                } else {
                    arrowColor = normal;
                }
            }
        } else if (flat) {
            if (empty || !enabled) {
                arrowColor = _renderer->arrowColor(option->palette, QPalette::Disabled, QPalette::WindowText);
            } else if (activeFocus && !hovered && down) {
                arrowColor = option->palette.color(QPalette::WindowText);
            } else {
                arrowColor = _renderer->arrowColor(option->palette, QPalette::WindowText);
            }
        } else if (empty || !enabled) {
            arrowColor = _renderer->arrowColor(option->palette, QPalette::Disabled, QPalette::ButtonText);
        } else {
            arrowColor = _renderer->arrowColor(option->palette, QPalette::ButtonText);
        }

        if (!enabled) {
            const QPalette::ColorRole sourceRole = editable || flat ? QPalette::WindowText : QPalette::ButtonText;
            arrowColor = KColorUtils::mix(BigPrivate::widgetSurfaceColor(option->palette, widget),
                                          _renderer->arrowColor(option->palette, QPalette::Active, sourceRole),
                                          AdwaitaMetrics::DisabledOpacity);
        }

        // arrow rect
        auto arrowRect(subControlRect(CC_ComboBox, option, SC_ComboBoxArrow, widget));

        // render
        _renderer->renderArrow(painter, arrowRect, arrowColor, ArrowDown);
    }
    return true;
}

//______________________________________________________________
bool Style::drawSpinBoxComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    const auto spinBoxOption(qstyleoption_cast<const QStyleOptionSpinBox *>(option));
    if (!spinBoxOption) {
        return true;
    }

    // store palette and rect
    const auto &palette(option->palette);
    const auto &rect(option->rect);

    if (option->subControls & SC_SpinBoxFrame) {
        // detect flat spinboxes
        bool flat(!spinBoxOption->frame);
        flat |= (rect.height() < 2 * Metrics::Frame_FrameWidth + Metrics::SpinBox_ArrowButtonWidth);
        if (flat) {
            const auto &background = palette.color(QPalette::Base);

            painter->setBrush(background);
            painter->setPen(Qt::NoPen);
            painter->drawRect(rect);

        } else {
            drawPrimitive(PE_FrameLineEdit, option, painter, widget);
        }
    }

    if (option->subControls & SC_SpinBoxUp) {
        renderSpinBoxArrow(SC_SpinBoxUp, spinBoxOption, painter, widget);
    }
    if (option->subControls & SC_SpinBoxDown) {
        renderSpinBoxArrow(SC_SpinBoxDown, spinBoxOption, painter, widget);
    }

    return true;
}

//______________________________________________________________
bool Style::drawSliderComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return true;
    }

    // copy rect and palette
    const auto &rect(option->rect);
    QPalette palette(option->palette);

    // copy state
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool mouseOver(enabled && (state & State_MouseOver));
    const bool hasFocus(enabled && (state & State_HasFocus));
    if (!enabled) {
        painter->save();
        painter->setOpacity(painter->opacity() * AdwaitaMetrics::DisabledOpacity);
        palette.setCurrentColorGroup(QPalette::Active);
    }

    // direction
    const bool horizontal(sliderOption->orientation == Qt::Horizontal);

    // retrieve rects of sub controls
    const auto grooveRect(subControlRect(CC_Slider, sliderOption, SC_SliderGroove, widget));
    const auto handleRect(subControlRect(CC_Slider, sliderOption, SC_SliderHandle, widget));
    const bool sunken(state & (State_On | State_Sunken));
    const bool visualFocus = widget ? hasFocus && widget->property(SliderVisualFocusProperty).toBool() : hasFocus;
    _animations->widgetStateEngine().updateState(widget, AnimationHover, (mouseOver || sunken) && enabled);
    _animations->widgetStateEngine().updateVisualFocus(widget, visualFocus && enabled);
    const qreal animatedHoverOpacity = _animations->widgetStateEngine().opacity(widget, AnimationHover);
    const qreal hoverOpacity = animatedHoverOpacity == AnimationData::OpacityInvalid ? ((mouseOver || sunken) && enabled ? 1.0 : 0.0) : animatedHoverOpacity;
    const qreal animatedFocusOpacity = _animations->widgetStateEngine().visualFocusOpacity(widget);
    const qreal focusOpacity = animatedFocusOpacity == AnimationData::OpacityInvalid ? (visualFocus && enabled ? 1.0 : 0.0) : animatedFocusOpacity;

    // tickmarks
    if (StyleConfigData::sliderDrawTickMarks() && (sliderOption->subControls & SC_SliderTickmarks)) {
        const bool upsideDown(sliderOption->upsideDown);
        const int tickPosition(sliderOption->tickPosition);
        const int available(pixelMetric(PM_SliderSpaceAvailable, option, widget));
        qint64 interval = sliderOption->tickInterval;
        if (interval < 1) {
            interval = sliderOption->pageStep;
        }
        if (interval >= 1) {
            // A range wider than the groove in pixels would draw ticks on top
            // of each other, and an application's range can be any int.
            const qint64 range = qint64(sliderOption->maximum) - sliderOption->minimum;
            interval = std::max(interval, range / std::max(available, 1) + 1);
            const int fudge(pixelMetric(PM_SliderLength, option, widget) / 2);
            qint64 current(sliderOption->minimum);

            // store tick lines
            QList<QLine> tickLines;
            if (horizontal) {
                if (tickPosition & QSlider::TicksAbove) {
                    tickLines.append(QLine(rect.left(),
                                           grooveRect.top() - Metrics::Slider_TickMarginWidth,
                                           rect.left(),
                                           grooveRect.top() - Metrics::Slider_TickMarginWidth - Metrics::Slider_TickLength));
                }
                if (tickPosition & QSlider::TicksBelow) {
                    tickLines.append(QLine(rect.left(),
                                           grooveRect.bottom() + Metrics::Slider_TickMarginWidth,
                                           rect.left(),
                                           grooveRect.bottom() + Metrics::Slider_TickMarginWidth + Metrics::Slider_TickLength));
                }

            } else {
                if (tickPosition & QSlider::TicksAbove) {
                    tickLines.append(QLine(grooveRect.left() - Metrics::Slider_TickMarginWidth,
                                           rect.top(),
                                           grooveRect.left() - Metrics::Slider_TickMarginWidth - Metrics::Slider_TickLength,
                                           rect.top()));
                }
                if (tickPosition & QSlider::TicksBelow) {
                    tickLines.append(QLine(grooveRect.right() + Metrics::Slider_TickMarginWidth,
                                           rect.top(),
                                           grooveRect.right() + Metrics::Slider_TickMarginWidth + Metrics::Slider_TickLength,
                                           rect.top()));
                }
            }

            // colors
            const auto reverse(option->direction == Qt::RightToLeft);
            // The ticks mark the slider's stops: the edge tone of other controls, 3:1.
            const auto base(_renderer->markRingColor(palette, false, false, false, false));
            const auto &highlight = hasHighlightNeutral(widget, option, mouseOver, hasFocus) ? _renderer->neutralText(palette) : palette.color(AccentRole);

            // A pen in device pixels: at a fractional scale a logical one
            // covers one or two device pixels depending on where the tick falls.
            const int tickWidth(qMax(1, qRound(painter->device()->devicePixelRatioF())));
            QPen basePen(base, tickWidth);
            QPen highlightPen(highlight, tickWidth);
            basePen.setCosmetic(true);
            highlightPen.setCosmetic(true);

            while (current <= sliderOption->maximum) {
                painter->setPen((enabled && current <= sliderOption->sliderPosition) ? highlightPen : basePen);

                // calculate positions and draw lines
                const int position(sliderPositionFromValue(sliderOption->minimum, sliderOption->maximum, int(current), available, upsideDown) + fudge);
                for (const QLine &tickLine : std::as_const(tickLines)) {
                    if (horizontal) {
                        painter->drawLine(tickLine.translated(reverse ? (rect.width() - position) : position, 0));
                    } else {
                        painter->drawLine(tickLine.translated(0, position));
                    }
                }

                // go to next position
                current += interval;
            }
        }
    }

    // groove
    if (sliderOption->subControls & SC_SliderGroove) {
        // base color
        const qreal grooveOpacity =
            AdwaitaMetrics::TroughOverlayAlpha + (AdwaitaMetrics::TroughHoverOverlayAlpha - AdwaitaMetrics::TroughOverlayAlpha) * hoverOpacity;
        const auto grooveColor(_renderer->alphaColor(palette.color(QPalette::WindowText), grooveOpacity));

        const bool upsideDown(sliderOption->upsideDown);

        // highlight color
        auto highlight = hasHighlightNeutral(widget, option, mouseOver, hasFocus) ? _renderer->neutralText(palette) : palette.color(AccentRole);
        highlight = KColorUtils::mix(highlight, palette.color(QPalette::HighlightedText), AdwaitaMetrics::ButtonFillMix * hoverOpacity);

        if (sliderOption->orientation == Qt::Horizontal) {
            auto leftRect(grooveRect);
            leftRect.setRight(handleRect.right() - Metrics::Slider_ControlThickness / 2);

            auto rightRect(grooveRect);
            rightRect.setLeft(handleRect.left() + Metrics::Slider_ControlThickness / 2);

            if (option->direction == Qt::RightToLeft) {
                std::swap(leftRect, rightRect);
            }

            // Background
            _renderer->renderTrough(painter, leftRect.united(rightRect), grooveColor);
            // Fill
            _renderer->renderTrough(painter, upsideDown ? rightRect : leftRect, highlight);

        } else {
            auto topRect(grooveRect);
            auto bottomRect(grooveRect);
            topRect.setBottom(handleRect.bottom() - Metrics::Slider_ControlThickness / 2);
            bottomRect.setTop(handleRect.top() + Metrics::Slider_ControlThickness / 2);

            // Background
            _renderer->renderTrough(painter, topRect.united(bottomRect), grooveColor);
            // Fill
            _renderer->renderTrough(painter, upsideDown ? bottomRect : topRect, highlight);
        }
    }

    // handle
    if (sliderOption->subControls & SC_SliderHandle) {
        // handle state

        // define colors
        const auto background = BigPrivate::sliderKnobColor(palette, mouseOver || sunken);
        const auto outline = _renderer->markRingColor(palette, false, mouseOver, false, sunken);
        const auto shadow(_renderer->shadowColor(palette, AdwaitaMetrics::SliderShadowAlpha));

        // render
        _renderer->renderSliderHandle(painter, handleRect, background, outline, shadow, sunken);
        _renderer->renderFocusRing(painter, handleRect, palette, focusOpacity, handleRect.width() / 2.0);
    }

    if (!enabled) {
        painter->restore();
    }

    return true;
}

//______________________________________________________________
bool Style::drawDialComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto sliderOption(qstyleoption_cast<const QStyleOptionSlider *>(option));
    if (!sliderOption) {
        return true;
    }

    QPalette palette(option->palette);
    const State &state(option->state);
    const bool enabled(state & State_Enabled);
    const bool mouseOver(enabled && (state & State_MouseOver));
    const bool hasFocus(enabled && (state & State_HasFocus));
    const bool sunken(state & (State_On | State_Sunken));
    const bool visualFocus = widget ? hasFocus && widget->property(DialVisualFocusProperty).toBool() : hasFocus;
    _animations->dialEngine().updateState(widget, AnimationHover, (mouseOver || sunken) && enabled);
    _animations->dialEngine().updateVisualFocus(widget, visualFocus && enabled);
    const qreal animatedHoverOpacity = _animations->dialEngine().opacity(widget, AnimationHover);
    const qreal hoverOpacity = animatedHoverOpacity == AnimationData::OpacityInvalid ? ((mouseOver || sunken) && enabled ? 1.0 : 0.0) : animatedHoverOpacity;
    const qreal animatedFocusOpacity = _animations->dialEngine().visualFocusOpacity(widget);
    const qreal focusOpacity = animatedFocusOpacity == AnimationData::OpacityInvalid ? (visualFocus && enabled ? 1.0 : 0.0) : animatedFocusOpacity;
    if (!enabled) {
        painter->save();
        painter->setOpacity(painter->opacity() * AdwaitaMetrics::DisabledOpacity);
        palette.setCurrentColorGroup(QPalette::Active);
    }

    // do not render tickmarks
    if (sliderOption->subControls & SC_DialTickmarks) { }

    // groove
    if (sliderOption->subControls & SC_DialGroove) {
        // groove rect
        auto grooveRect(subControlRect(CC_Dial, sliderOption, SC_SliderGroove, widget));

        // groove
        const qreal grooveOpacity =
            AdwaitaMetrics::TroughOverlayAlpha + (AdwaitaMetrics::TroughHoverOverlayAlpha - AdwaitaMetrics::TroughOverlayAlpha) * hoverOpacity;
        const auto grooveColor(KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), grooveOpacity));

        // angles
        const qreal first(dialAngle(sliderOption, sliderOption->minimum));
        const qreal last(dialAngle(sliderOption, sliderOption->maximum));

        // render groove
        _renderer->renderDialGroove(painter, grooveRect, grooveColor, first, last);

        // highlight
        auto highlight = palette.color(AccentRole);
        highlight = KColorUtils::mix(highlight, palette.color(QPalette::HighlightedText), AdwaitaMetrics::ButtonFillMix * hoverOpacity);

        // angles
        const qreal second(dialAngle(sliderOption, sliderOption->sliderPosition));

        // render contents
        _renderer->renderDialGroove(painter, grooveRect, highlight, first, second);
    }

    // handle
    if (sliderOption->subControls & SC_DialHandle) {
        // get handle rect
        auto handleRect(subControlRect(CC_Dial, sliderOption, SC_DialHandle, widget));
        handleRect = centerRect(handleRect, Metrics::Slider_ControlThickness, Metrics::Slider_ControlThickness);

        // handle state
        const bool handleActive(mouseOver && handleRect.contains(_animations->dialEngine().position(widget)));

        // animation state
        _animations->dialEngine().setHandleRect(widget, handleRect);

        // define colors
        const auto background = BigPrivate::sliderKnobColor(palette, handleActive && mouseOver);
        const auto outline = _renderer->markRingColor(palette, false, handleActive && mouseOver, false, false);
        const auto shadow(_renderer->shadowColor(palette, AdwaitaMetrics::SliderShadowAlpha));

        // render
        _renderer->renderSliderHandle(painter, handleRect, background, outline, shadow, sunken);
        _renderer->renderFocusRing(painter, handleRect, palette, focusOpacity, handleRect.width() / 2.0);
    }

    if (!enabled) {
        painter->restore();
    }
    return true;
}

//______________________________________________________________
bool Style::drawScrollBarComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    if (!option) {
        qCWarning(BIG_QT_THEME) << "Style::drawScrollBarComplexControl: Style can't draw scrollbar without options";
        return true;
    }
    const bool enabled = option->state & State_Enabled;
    if (!enabled) {
        return true;
    }

    // the animation for QStyle::SC_ScrollBarGroove is special: it will animate
    // the opacity of everything else as well, included slider and arrows
    qreal opacity(_animations->scrollBarEngine().opacity(widget, QStyle::SC_ScrollBarGroove));
    const bool mouseOver((enabled) && (option->state & State_MouseOver));

    if (opacity == AnimationData::OpacityInvalid) {
        opacity = (mouseOver ? 1.0 : 0.0);
    }
    const qreal grooveProgress = qBound(0.0, opacity, 1.0);

    if (StyleConfigData::scrollBarSeparator()) {
        QRect separatorRect;
        if (option->state & State_Horizontal) {
            separatorRect = QRect(0, 0, option->rect.width(), PenWidth::Frame);
        } else {
            separatorRect = alignedRect(option->direction, Qt::AlignLeft, QSize(PenWidth::Frame, option->rect.height()), option->rect);
        }

        _renderer->renderScrollBarBorder(painter, separatorRect, _renderer->alphaColor(option->palette.color(QPalette::Text), _renderer->frameIntensityBias()));
    }

    // render full groove directly, rather than using the addPage and subPage control element methods
    if ((grooveProgress > 0) && option->subControls & SC_ScrollBarGroove) {
        // retrieve groove rectangle
        auto grooveRect(subControlRect(CC_ScrollBar, option, SC_ScrollBarGroove, widget));

        // need to make it center due to the thin line separator
        if (option->state & State_Horizontal) {
            grooveRect.setTop(PenWidth::Frame);
        } else if (option->direction == Qt::RightToLeft) {
            grooveRect.setRight(grooveRect.right() - qRound(PenWidth::Frame));
        } else {
            grooveRect.setLeft(PenWidth::Frame);
        }

        const auto &palette(option->palette);
        const qreal grooveAlpha = AdwaitaMetrics::ScrollBarGrooveAlpha;
        const auto color(_renderer->alphaColor(palette.color(QPalette::WindowText), grooveAlpha * grooveProgress));
        const auto &state(option->state);
        const bool horizontal(state & State_Horizontal);
        const int expandedWidth = AdwaitaMetrics::scrollBarSizes().handleWidth;
        const int restingWidth = AdwaitaMetrics::scrollBarSizes().restingHandleWidth;

        const int grooveWidth = qRound(restingWidth + (expandedWidth - restingWidth) * grooveProgress);
        grooveRect = horizontal ? centerRect(grooveRect, grooveRect.width(), grooveWidth) : centerRect(grooveRect, grooveWidth, grooveRect.height());

        // render
        _renderer->renderScrollBarGroove(painter, grooveRect, color);
    }

    // call base class primitive
    ParentStyleClass::drawComplexControl(CC_ScrollBar, option, painter, widget);

    return true;
}

//______________________________________________________________
bool Style::drawTitleBarComplexControl(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // cast option and check
    const auto titleBarOption(qstyleoption_cast<const QStyleOptionTitleBar *>(option));
    if (!titleBarOption) {
        return true;
    }

    // store palette and rect
    auto palette(option->palette);
    const auto &rect(option->rect);

    const State &flags(option->state);
    const bool enabled(flags & State_Enabled);
    const bool active(enabled && (titleBarOption->titleBarState & Qt::WindowActive));
    QColor titleBarColor = palette.color(QPalette::Button);
    titleBarColor.setAlpha(255);

    if (titleBarOption->subControls & SC_TitleBarLabel) {
        // render background
        painter->setClipRect(rect);
        const auto outline = KColorUtils::mix(palette.color(QPalette::Button), palette.color(QPalette::ButtonText), AdwaitaMetrics::BorderAlpha);
        const auto background(titleBarColor);
        _renderer->renderTabWidgetFrame(painter, rect.adjusted(-1, -1, 1, 3), background, outline, CornersTop);


        // render text
        palette.setColor(QPalette::WindowText, palette.color(QPalette::ButtonText));
        const auto textRect(subControlRect(CC_TitleBar, option, SC_TitleBarLabel, widget));
        auto font = painter->font();
        font = withWeight(font, QFont::DemiBold);
        painter->setFont(font);
        ParentStyleClass::drawItemText(painter, textRect, Qt::AlignCenter, palette, active, titleBarOption->text, QPalette::WindowText);
    }

    // buttons
    static const QList<SubControl> subControls = {SC_TitleBarMinButton,
                                                  SC_TitleBarMaxButton,
                                                  SC_TitleBarCloseButton,
                                                  SC_TitleBarNormalButton,
                                                  SC_TitleBarSysMenu};

    // loop over supported buttons
    for (const SubControl &subControl : subControls) {
        // skip if not requested
        if (!(titleBarOption->subControls & subControl)) {
            continue;
        }

        // find matching icon
        QIcon icon;
        switch (subControl) {
        case SC_TitleBarMinButton:
            icon = standardIcon(SP_TitleBarMinButton, option, widget);
            break;
        case SC_TitleBarMaxButton:
            icon = standardIcon(SP_TitleBarMaxButton, option, widget);
            break;
        case SC_TitleBarCloseButton:
            icon = standardIcon(SP_TitleBarCloseButton, option, widget);
            break;
        case SC_TitleBarNormalButton:
            icon = standardIcon(SP_TitleBarNormalButton, option, widget);
            break;
        case SC_TitleBarSysMenu:
            icon = titleBarOption->icon;
            break;
        default:
            break;
        }

        // check icon
        if (icon.isNull()) {
            continue;
        }

        // define icon rect
        auto iconRect(subControlRect(CC_TitleBar, option, subControl, widget));
        if (iconRect.isEmpty()) {
            continue;
        }

        // active state
        const bool subControlActive(titleBarOption->activeSubControls & subControl);

        // mouse over state
        const bool mouseOver(!subControlActive && widget && iconRect.translated(widget->mapToGlobal(QPoint(0, 0))).contains(QCursor::pos()));

        const qreal hoverProgress = mouseOver || subControlActive ? 1.0 : 0.0;
        const qreal pressedProgress = subControlActive ? 1.0 : 0.0;
        const qreal hoverMix = AdwaitaMetrics::ButtonFillMix + (AdwaitaMetrics::ButtonHoverMix - AdwaitaMetrics::ButtonFillMix) * hoverProgress;
        const qreal fillMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedProgress;
        const auto fill = KColorUtils::mix(palette.color(QPalette::Button), palette.color(QPalette::ButtonText), fillMix);
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawEllipse(QRectF(iconRect));

        // adjust iconRect
        const int iconWidth(pixelMetric(PM_SmallIconSize, option, widget));
        const QSize iconSize(iconWidth, iconWidth);
        iconRect = centerRect(iconRect, iconSize);

        // set icon mode and state
        QIcon::Mode iconMode;
        QIcon::State iconState;

        iconMode = enabled ? QIcon::Normal : QIcon::Disabled;
        iconState = QIcon::Off;

        // get pixmap and render
        const qreal dpr = _renderer->devicePixelRatio(painter);
        const QPixmap pixmap = _renderer->coloredIcon(icon, option->palette, iconSize, dpr, iconMode, iconState);
        drawItemPixmap(painter, iconRect, Qt::AlignCenter, pixmap);
    }

    return true;
}

//____________________________________________________________________________________________________
void Style::renderSpinBoxArrow(const SubControl &subControl, const QStyleOptionSpinBox *option, QPainter *painter, const QWidget *widget) const
{
    const auto &palette(option->palette);
    const State &state(option->state);

    // enable state
    bool enabled(state & State_Enabled);

    // check steps enable step
    const bool atLimit((subControl == SC_SpinBoxUp && !(option->stepEnabled & QAbstractSpinBox::StepUpEnabled))
                       || (subControl == SC_SpinBoxDown && !(option->stepEnabled & QAbstractSpinBox::StepDownEnabled)));

    // update enabled state accordingly
    enabled &= !atLimit;

    const QRect buttonRect(subControlRect(CC_SpinBox, option, subControl, widget));
    const bool isHovered(enabled && option->state.testFlag(State_MouseOver) && option->activeSubControls.testFlag(subControl));
    const bool isPressed(isHovered && option->state.testFlag(State_Sunken));
    _animations->spinBoxEngine().updateState(widget, subControl, isHovered);
    const qreal animatedHoverOpacity = _animations->spinBoxEngine().opacity(widget, subControl);
    const qreal hoverOpacity = animatedHoverOpacity == AnimationData::OpacityInvalid ? (isHovered ? 1.0 : 0.0) : animatedHoverOpacity;
    const qreal pressedOpacity = isPressed ? 1.0 : 0.0;
    // The same state as the field the step sits in (drawFrameLineEditPrimitive).
    const auto group = palette.currentColorGroup() == QPalette::Inactive ? QPalette::Inactive : QPalette::Active;
    const QColor parentSurface = BigPrivate::widgetSurfaceColor(palette, widget, group);
    const QColor surface = option->frame ? BigPrivate::entryFill(parentSurface, palette.color(group, QPalette::Text)) : parentSurface;
    const QColor text = palette.color(group, QPalette::Text);

    if (!option->frame) {
        const qreal hoverMix = AdwaitaMetrics::ButtonFillMix + (AdwaitaMetrics::ButtonHoverMix - AdwaitaMetrics::ButtonFillMix) * hoverOpacity;
        const qreal fillMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedOpacity;
        QColor fillColor = KColorUtils::mix(surface, palette.color(group, QPalette::ButtonText), fillMix);
        QColor symbolColor = text;
        if (!enabled) {
            fillColor = KColorUtils::mix(surface, fillColor, AdwaitaMetrics::DisabledOpacity);
            symbolColor = KColorUtils::mix(surface, symbolColor, AdwaitaMetrics::DisabledOpacity);
        }
        const QRectF circleRect = centerRect(buttonRect, AdwaitaMetrics::SpinButtonDiameter, AdwaitaMetrics::SpinButtonDiameter);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fillColor);
        painter->drawEllipse(circleRect);
        QPen symbolPen(symbolColor, 2);
        symbolPen.setCapStyle(Qt::RoundCap);
        painter->setPen(symbolPen);
        const QPointF center = circleRect.center();
        painter->drawLine(center + QPointF(-5, 0), center + QPointF(5, 0));
        if (subControl == SC_SpinBoxUp) {
            painter->drawLine(center + QPointF(0, -5), center + QPointF(0, 5));
        }
        painter->restore();
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const qreal hoverAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
    const qreal overlayAlpha = hoverAlpha + (AdwaitaMetrics::PressedOverlayAlpha - hoverAlpha) * pressedOpacity;
    if (overlayAlpha > 0) {
        painter->fillRect(buttonRect, KColorUtils::mix(surface, text, overlayAlpha));
    }

    QColor symbolColor = text;
    QColor separatorColor = _renderer->alphaColor(text, AdwaitaMetrics::SpinButtonSeparatorAlpha);
    if (!enabled) {
        symbolColor = KColorUtils::mix(surface, symbolColor, AdwaitaMetrics::DisabledOpacity);
        separatorColor = KColorUtils::mix(surface, separatorColor, AdwaitaMetrics::DisabledOpacity);
    }
    const qreal separatorX = option->direction == Qt::RightToLeft ? buttonRect.right() : buttonRect.left();
    painter->setPen(QPen(separatorColor, 1));
    painter->drawLine(QPointF(separatorX, buttonRect.top()), QPointF(separatorX, buttonRect.bottom()));

    QPen symbolPen(symbolColor, 2);
    symbolPen.setCapStyle(Qt::RoundCap);
    painter->setPen(symbolPen);
    const QPointF center = QRectF(buttonRect).center();
    painter->drawLine(center + QPointF(-5, 0), center + QPointF(5, 0));
    if (subControl == SC_SpinBoxUp) {
        painter->drawLine(center + QPointF(0, -5), center + QPointF(0, 5));
    }
    painter->restore();
    return;
}

//______________________________________________________________________________
qreal Style::dialAngle(const QStyleOptionSlider *sliderOption, int value) const
{
    // calculate angle at which handle needs to be drawn
    qreal angle(0);
    if (sliderOption->maximum == sliderOption->minimum) {
        angle = M_PI / 2;
    } else {
        qreal fraction(qreal(value - sliderOption->minimum) / qreal(sliderOption->maximum - sliderOption->minimum));
        if (!sliderOption->upsideDown) {
            fraction = 1 - fraction;
        }

        if (sliderOption->dialWrapping) {
            angle = 1.5 * M_PI - fraction * 2 * M_PI;
        } else {
            angle = (M_PI * 8 - fraction * 10 * M_PI) / 6;
        }
    }

    return angle;
}

//____________________________________________________________________________________
QIcon Style::toolBarExtensionIcon(StandardPixmap standardPixmap, const QStyleOption *option, const QWidget *widget) const
{
    // store palette
    // due to Qt, it is not always safe to assume that either option, nor widget are defined
    QPalette palette;
    if (option) {
        palette = option->palette;
    } else if (widget) {
        palette = widget->palette();
    } else {
        palette = QApplication::palette();
    }

    const auto direction = option ? option->direction : QGuiApplication::layoutDirection();

    // convenience class to map color to icon mode
    struct IconData {
        QColor _color;
        QIcon::Mode _mode;
        QIcon::State _state;
    };

    // map colors to icon states
    const QList<IconData> iconTypes = {{palette.color(QPalette::Active, QPalette::WindowText), QIcon::Normal, QIcon::Off},
                                       {palette.color(QPalette::Active, QPalette::WindowText), QIcon::Selected, QIcon::Off},
                                       {palette.color(QPalette::Active, QPalette::WindowText), QIcon::Active, QIcon::Off},
                                       {palette.color(QPalette::Disabled, QPalette::WindowText), QIcon::Disabled, QIcon::Off},

                                       {palette.color(QPalette::Active, QPalette::HighlightedText), QIcon::Normal, QIcon::On},
                                       {palette.color(QPalette::Active, QPalette::HighlightedText), QIcon::Selected, QIcon::On},
                                       {palette.color(QPalette::Active, QPalette::WindowText), QIcon::Active, QIcon::On},
                                       {palette.color(QPalette::Disabled, QPalette::WindowText), QIcon::Disabled, QIcon::On}};

    // default icon sizes
    static const QList<int> iconSizes = {8, 16, 22, 32, 48};

    // decide arrow orientation
    const ArrowOrientation orientation(standardPixmap == SP_ToolBarHorizontalExtensionButton ? (direction == Qt::RightToLeft ? ArrowLeft : ArrowRight)
                                                                                             : ArrowDown);

    // create icon and fill
    QIcon icon;
    for (const IconData &iconData : iconTypes) {
        for (const int &iconSize : iconSizes) {
            // create pixmap
            QPixmap pixmap(iconSize, iconSize);
            pixmap.fill(Qt::transparent);

            // render
            QPainter painter(&pixmap);

            // icon size
            const int fixedIconSize(pixelMetric(QStyle::PM_SmallIconSize, option, widget));
            const QRect fixedRect(0, 0, fixedIconSize, fixedIconSize);

            painter.setWindow(fixedRect);
            painter.translate(standardPixmap == SP_ToolBarHorizontalExtensionButton ? QPoint(1, 0) : QPoint(0, 1));
            _renderer->renderArrow(&painter, fixedRect, iconData._color, orientation);
            painter.end();

            // add to icon
            icon.addPixmap(pixmap, iconData._mode, iconData._state);
        }
    }

    return icon;
}

//____________________________________________________________________________________
QIcon Style::titleBarButtonIcon(StandardPixmap standardPixmap, const QStyleOption *option, const QWidget *widget) const
{
    DecorationButtonType buttonType;
    bool checked = false;
    switch (standardPixmap) {
    case SP_TitleBarNormalButton:
        buttonType = DecorationButtonType::Maximize;
        checked = true;
        break;
    case SP_TitleBarMinButton:
        buttonType = DecorationButtonType::Minimize;
        break;
    case SP_TitleBarMaxButton:
        buttonType = DecorationButtonType::Maximize;
        break;
    case SP_TitleBarCloseButton:
    case SP_DockWidgetCloseButton:
        buttonType = DecorationButtonType::Close;
        break;
    default:
        return QIcon();
    }

    // Qt may pass neither an option nor a widget.
    const QPalette palette = option ? option->palette : widget ? widget->palette() : QApplication::palette();
    return QIcon(new BigPrivate::WindowButtonIconEngine(buttonType, checked, palette));
}

//____________________________________________________________________
bool Style::isQtQuickControl(const QStyleOption *option) const
{
#if BREEZE_HAVE_QTQUICK
    if (option && isQuickItem(option->styleObject)) {
        _windowDrag->registerQuickItem(option->styleObject);
        _animations->registerWidget(option->styleObject);
        return true;
    }
#else
    Q_UNUSED(option);
#endif
    return false;
}

//____________________________________________________________________
bool Style::showIconsInMenuItems() const
{
    return !QApplication::testAttribute(Qt::AA_DontShowIconsInMenus);
}

//____________________________________________________________________
bool Style::showsThrough(const QWidget *widget) const
{
    return AdwaitaMetrics::windowOpacity() < 1.0 && _renderer->hasAlphaChannel(widget->window());
}

void Style::updateTranslucentPlanes(QWidget *widget) const
{
    if (auto scrollArea = qobject_cast<QAbstractScrollArea *>(widget)) {
        if (BigPrivate::updateTranslucentViewport(scrollArea, showsThrough(scrollArea))) {
            scrollArea->viewport()->update();
        }
    } else if (widget->inherits("DolphinStatusBar")) {
        BigPrivate::updateStatusBarPlane(widget, !showsThrough(widget));
    }
}

bool Style::showIconsOnPushButtons() const
{
    return StyleConfigData::adwaitaShowIconsOnPushButtons();
}

//____________________________________________________________________
bool Style::hasAlteredBackground(const QWidget *widget) const
{
    // check widget
    if (!widget) {
        return false;
    }

    // check property
    const QVariant property(widget->property(PropertyNames::alteredBackground));
    if (property.isValid()) {
        return property.toBool();
    }

    // check if widget is of relevant type
    bool hasAlteredBackground(false);
    if (const auto groupBox = qobject_cast<const QGroupBox *>(widget)) {
        hasAlteredBackground = false;
    } else if (const auto tabWidget = qobject_cast<const QTabWidget *>(widget)) {
        hasAlteredBackground = !tabWidget->documentMode();
    } else if (qobject_cast<const QMenu *>(widget)) {
        hasAlteredBackground = true;
    } else if (StyleConfigData::dockWidgetDrawFrame() && qobject_cast<const QDockWidget *>(widget)) {
        hasAlteredBackground = true;
    }

    if (widget->parentWidget() && !hasAlteredBackground) {
        hasAlteredBackground = this->hasAlteredBackground(widget->parentWidget());
    }
    const_cast<QWidget *>(widget)->setProperty(PropertyNames::alteredBackground, hasAlteredBackground);
    return hasAlteredBackground;
}

bool Style::hasHighlightNeutral(const QObject *widget, const QStyleOption *option, [[maybe_unused]] bool mouseOver, [[maybe_unused]] bool focus) const
{
    if (!widget && (!option || !option->styleObject)) {
        return false;
    }

    const QObject *styleObject = widget;
    if (!styleObject) {
        styleObject = option->styleObject;
    }

    const QVariant property(styleObject->property(PropertyNames::highlightNeutral));
    if (property.isValid()) {
        return property.toBool();
    }
    return false;
}

}
