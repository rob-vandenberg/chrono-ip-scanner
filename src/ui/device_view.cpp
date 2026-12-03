// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono IP Scanner, a program that finds the devices on a network.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "device_view.h"

#include "device_filter_model.h"
#include "device_list_model.h"
#include "expand_collapse_header.h"
#include "fixed_places.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "toolbar_icon.h"

#include <QApplication>
#include <QCursor>
#include <QDrag>
#include <QEvent>
#include <QHeaderView>
#include <QMimeData>
#include <QMenu>
#include <QPainter>
#include <QSettings>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QToolButton>

// --- Version ------------------------------------------------------------
// device_view.cpp 1.2.74

// --- Version history ----------------------------------------------------
// v1.2.74: "not recognized" at the end of a service's row drawn grey
// v1.0.57: The Expand/Collapse button in the header's corner; the Status column as much wider as its cell; the
//          status icon centred under the word Status
// v0.0.25: The dragged rows 30% opaque, as in the reference program
// v0.0.21: The owner's first-start column widths
// v0.0.20: Rows 24 pixels high; larger row icons (the owner)
// v0.0.5: Initial release

namespace chrono_ip_scanner {

namespace {

// The widths at the first start, in the program's pixels at 100%: the owner's own for the columns shown then (his
// screenshot of 0.0.20); the reference program's, enlarged as its pixels are, for NetBIOS group, User and Date, which
// are hidden then (0 here). The Results and the Favorites tab start alike.
constexpr int firstWidths[DeviceListModel::ColumnCount] = {70, 165, 120, 0, 325, 150, 0, 0, 200};
// The reference program's widths of the columns hidden at the first start, in its pixels (measured from its captures).
constexpr int referenceWidths[DeviceListModel::ColumnCount] = {97, 188, 123, 120, 261, 134, 100, 140, 206};
// The row height is the owner's own, in the program's pixels at 100%: 24.
constexpr int rowHeight = 24;
// The row icons' box, in the program's pixels at 100%: the drawn monitor then stands about 16 pixels high, as the
// reference program's icon does (the owner).
constexpr int rowIconPixels = 21;
// Set once the Status column was widened by the Expand/Collapse cell (1.0.57): kept widths from before lack it.
const QString cellWidenedKey = QStringLiteral("/status-has-cell");

// Every row as high as the owner's row height, never lower than its text needs; a row under a device drawn from the Name column on, so its text
// stands under the device's name and may run across the other columns.
class RowDelegate : public QStyledItemDelegate
{
public:
    RowDelegate(QTreeView* view)
        : QStyledItemDelegate(view)
        , m_view(view)
    {
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(std::max(size.height(), scaledSize(rowHeight)));
        return size;
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        if (!index.parent().isValid()) {
            if (index.column() == DeviceListModel::Status) {
                // The status icon centred in its cell, under the word Status (B6, item 10).
                // The cell as the style draws it, without the icon; then the icon in the middle of the cell.
                QStyleOptionViewItem cell(option);
                initStyleOption(&cell, index);
                const QIcon icon = cell.icon;
                cell.icon = QIcon();
                cell.features &= ~QStyleOptionViewItem::HasDecoration;
                const QWidget* widget = cell.widget;
                QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
                style->drawControl(QStyle::CE_ItemViewItem, &cell, painter, widget);
                const QRect place = QStyle::alignedRect(cell.direction, Qt::AlignCenter, cell.decorationSize, cell.rect);
                const QIcon::Mode mode = !(cell.state & QStyle::State_Enabled) ? QIcon::Disabled
                                         : (cell.state & QStyle::State_Selected) ? QIcon::Selected
                                                                                 : QIcon::Normal;
                icon.paint(painter, place, Qt::AlignCenter, mode);
                return;
            }
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        QStyleOptionViewItem moved(option);
        const int nameAt = m_view->header()->sectionViewportPosition(DeviceListModel::Name);
        moved.rect.setLeft(std::max(option.rect.left(), nameAt));
        const QString tail = index.data(DeviceListModel::GreyTailRole).toString();
        if (tail.isEmpty()) {
            QStyledItemDelegate::paint(painter, moved, index);
            return;
        }
        // "..., not recognized[, banner]": the row as always up to the grey part, then that part grey, then the rest.
        QStyleOptionViewItem cell(moved);
        initStyleOption(&cell, index);
        const QString text = cell.text;
        const qsizetype at = text.lastIndexOf(tail);
        const QString rest = at >= 0 ? text.mid(at + tail.size()) : QString();
        cell.text = at >= 0 ? text.left(at) : text;
        const QWidget* widget = cell.widget;
        QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &cell, painter, widget);
        QRect place = style->subElementRect(QStyle::SE_ItemViewItemText, &cell, widget);
        const int margin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, widget) + 1;
        place.setLeft(place.left() + margin + cell.fontMetrics.horizontalAdvance(cell.text));
        painter->save();
        painter->setFont(cell.font);
        painter->setPen(cell.palette.color(cell.state & QStyle::State_Selected ? QPalette::HighlightedText
                                                                                : QPalette::PlaceholderText));
        const bool chosen = cell.state & QStyle::State_Selected;
        painter->drawText(place, int(cell.displayAlignment), cell.fontMetrics.elidedText(tail, Qt::ElideRight, place.width()));
        place.setLeft(place.left() + cell.fontMetrics.horizontalAdvance(tail));
        painter->setPen(cell.palette.color(chosen ? QPalette::HighlightedText : QPalette::Text));
        painter->drawText(place, int(cell.displayAlignment), cell.fontMetrics.elidedText(rest, Qt::ElideRight, place.width()));
        painter->restore();
    }

private:
    QTreeView* m_view;
};

} // namespace

DeviceView::DeviceView(DeviceListModel& model, DeviceFilterModel& filter, QSettings& settings, const QString& group,
                       QWidget* parent)
    : QTreeView(parent)
    , m_model(model)
    , m_filter(filter)
    , m_settings(settings)
    , m_group(group)
{
    setModel(&m_filter);
    setItemDelegate(new RowDelegate(this));
    setUniformRowHeights(true);
    setSortingEnabled(true);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    // Rename and Edit comment open the editor themselves (B7.6).
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setAllColumnsShowFocus(true);
    setIconSize(QSize(scaledSize(rowIconPixels), scaledSize(rowIconPixels)));
    whenScaled(this, [this] { setIconSize(QSize(scaledSize(rowIconPixels), scaledSize(rowIconPixels))); });

    // The Expand/Collapse button in the header's corner, above the fold arrows (B6, item 10).
    auto* top = new ExpandCollapseHeader(this, false);
    setHeader(top);
    m_toggle = top->button();
    m_toggle->setToolTip(tr("Expand/Collapse"));
    m_toggle->setIcon(toolbarIcon(QStringLiteral("expand-collapse")));
    connect(m_toggle, &QToolButton::clicked, this, &DeviceView::toggleRows);
    top->setSectionsMovable(false);
    top->setDefaultAlignment(Qt::AlignCenter);
    top->setStretchLastSection(false);
    top->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(top, &QHeaderView::customContextMenuRequested, this, &DeviceView::showColumnMenu);
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        setScaledSection(top, column, firstWidths[column] > 0
                                          ? firstWidths[column]
                                          : static_cast<int>(referenceWidths[column] * referenceFactor()));
    }
    // At the first start: NetBIOS group, User and Date hidden, sorted by IP (B6.1, B6.3).
    for (const int hidden : {DeviceListModel::NetbiosGroup, DeviceListModel::User, DeviceListModel::Date}) {
        setColumnHidden(hidden, true);
    }
    sortByColumn(DeviceListModel::Ip, Qt::AscendingOrder);
    const QByteArray kept = m_settings.value(m_group + QStringLiteral("/columns")).toByteArray();
    if (!kept.isEmpty()) {
        top->restoreState(kept);
    }
    // Status is always shown.
    setColumnHidden(DeviceListModel::Status, false);
    // The Status column as much wider as the button's cell, once, so its word keeps its room (B6, item 10).
    if (!m_settings.value(m_group + cellWidenedKey, false).toBool()) {
        top->resizeSection(DeviceListModel::Status, top->sectionSize(DeviceListModel::Status) + top->cellsWidth());
    }
    // The icon as large as the scale draws it.
    whenScaled(this, [this] {
        const int side = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
        m_toggle->setIconSize({side, side});
    });
    for (const auto signal : {&QAbstractItemModel::rowsInserted, &QAbstractItemModel::rowsRemoved}) {
        connect(&m_filter, signal, this, &DeviceView::showToggle);
    }
    connect(&m_filter, &QAbstractItemModel::modelReset, this, &DeviceView::showToggle);
    connect(&m_filter, &QAbstractItemModel::layoutChanged, this, &DeviceView::showToggle);
    showToggle();

    connect(&m_filter, &QAbstractItemModel::rowsInserted, this, &DeviceView::spanDetailRows);
    connect(&m_filter, &QAbstractItemModel::layoutChanged, this, [this] {
        for (int row = 0; row < m_filter.rowCount(); ++row) {
            const QModelIndex device = m_filter.index(row, 0);
            spanDetailRows(device, 0, m_filter.rowCount(device) - 1);
        }
    });
    connect(&m_filter, &QAbstractItemModel::modelReset, this, [this] {
        for (int row = 0; row < m_filter.rowCount(); ++row) {
            const QModelIndex device = m_filter.index(row, 0);
            spanDetailRows(device, 0, m_filter.rowCount(device) - 1);
        }
    });
}

void DeviceView::showToggle()
{
    bool anyArrow = false;
    for (int row = 0; row < m_filter.rowCount() && !anyArrow; ++row) {
        anyArrow = m_filter.rowCount(m_filter.index(row, 0)) > 0;
    }
    m_toggle->setEnabled(anyArrow);
}

void DeviceView::toggleRows()
{
    // Only the devices shown: what the search or the Show ticks hide stays as it is. One closed: all open; all open:
    // all closed.
    QList<QModelIndex> devices;
    bool anyClosed = false;
    for (int row = 0; row < m_filter.rowCount(); ++row) {
        const QModelIndex device = m_filter.index(row, 0);
        if (m_filter.rowCount(device) > 0) {
            devices.append(device);
            anyClosed = anyClosed || !isExpanded(device);
        }
    }
    for (const QModelIndex& device : devices) {
        setExpanded(device, anyClosed);
    }
}

void DeviceView::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::PaletteChange) {
        // The theme changed: the icon follows it.
        m_toggle->setIcon(toolbarIcon(QStringLiteral("expand-collapse")));
    }
    QTreeView::changeEvent(event);
}

void DeviceView::spanDetailRows(const QModelIndex& parent, int first, int last)
{
    if (!parent.isValid()) {
        for (int row = first; row <= last; ++row) {
            const QModelIndex device = m_filter.index(row, 0);
            spanDetailRows(device, 0, m_filter.rowCount(device) - 1);
        }
        return;
    }
    for (int row = first; row <= last; ++row) {
        setFirstColumnSpanned(row, parent, true);
    }
}

void DeviceView::setUserAndDateAvailable(bool available)
{
    m_userAndDateAvailable = available;
    if (!available) {
        setColumnHidden(DeviceListModel::User, true);
        setColumnHidden(DeviceListModel::Date, true);
    }
}

void DeviceView::keepColumns()
{
    m_settings.setValue(m_group + QStringLiteral("/columns"), header()->saveState());
    m_settings.setValue(m_group + cellWidenedKey, true);
}

void DeviceView::showColumnMenu(const QPoint& at)
{
    QMenu menu(this);
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        QAction* action = menu.addAction(DeviceListModel::columnName(column));
        action->setCheckable(true);
        action->setChecked(!isColumnHidden(column));
        const bool fixed = column == DeviceListModel::Status;
        const bool waiting = (column == DeviceListModel::User || column == DeviceListModel::Date)
                             && !m_userAndDateAvailable;
        action->setEnabled(!fixed && !waiting);
        connect(action, &QAction::toggled, this, [this, column](bool shown) {
            setColumnHidden(column, !shown);
            keepColumns();
        });
    }
    menu.exec(header()->viewport()->mapToGlobal(at));
}

QPixmap DeviceView::dragPicture(QPoint* hotSpot) const
{
    // The selected rows as they are drawn now, cut to the part of the list that can be seen; rows between them that
    // are not selected are left out.
    QList<QRect> selected;
    QRect rows;
    for (const QModelIndex& index : selectionModel()->selectedRows()) {
        QRect row = visualRect(index);
        row.setLeft(0);
        row.setRight(viewport()->width() - 1);
        row &= viewport()->rect();
        if (!row.isEmpty()) {
            selected.append(row);
            rows |= row;
        }
    }
    if (rows.isEmpty()) {
        return {};
    }
    const QPixmap drawn = viewport()->grab(rows);
    QPixmap picture(drawn.size());
    picture.setDevicePixelRatio(drawn.devicePixelRatio());
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setOpacity(0.3); // the reference program's: the place to drop shows through
    for (const QRect& row : selected) {
        const QRect at = row.translated(-rows.topLeft());
        painter.drawPixmap(at, drawn, QRectF(QPointF(at.topLeft()) * drawn.devicePixelRatio(),
                                             QSizeF(at.size()) * drawn.devicePixelRatio()).toRect());
    }
    painter.end();
    if (hotSpot != nullptr) {
        *hotSpot = viewport()->mapFromGlobal(QCursor::pos()) - rows.topLeft();
    }
    return picture;
}

void DeviceView::startDrag(Qt::DropActions supportedActions)
{
    QModelIndexList dragged;
    for (const QModelIndex& index : selectedIndexes()) {
        if (model()->flags(index).testFlag(Qt::ItemIsDragEnabled)) {
            dragged.append(index);
        }
    }
    QMimeData* data = dragged.isEmpty() ? nullptr : model()->mimeData(dragged);
    if (data == nullptr) {
        return;
    }
    auto* drag = new QDrag(this);
    drag->setMimeData(data);
    QPoint hotSpot;
    const QPixmap picture = dragPicture(&hotSpot);
    if (!picture.isNull()) {
        drag->setPixmap(picture);
        drag->setHotSpot(hotSpot);
    }
    drag->exec(supportedActions, defaultDropAction());
}

} // namespace chrono_ip_scanner
