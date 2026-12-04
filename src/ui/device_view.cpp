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
#include "language_switch.h"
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

#include <algorithm>

// --- Version ------------------------------------------------------------
// device_view.cpp 1.3.111

// --- Version history ----------------------------------------------------
// v1.3.111: The column names and the rows follow a change of language (changelist BW)
// v1.2.93: A chosen row under a device marked across the whole row, as a device row
// v1.2.96: Expand/Collapse is a sticky toggle: on, every device is open, new ones too; remembered per list
// v1.2.91: View > Fit columns: the columns share the list's width, a dragged edge moves its neighbour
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
const QString ownWidthsKey = QStringLiteral("/own-widths");
const QString sharesKey = QStringLiteral("/shares");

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
    // It stays pressed in while it is on, as the eye in Settings > Profiles, Services (the owner, 4 December 2026).
    auto* top = new ExpandCollapseHeader(this, false, true);
    setHeader(top);
    m_toggle = top->button();
    // The column names and the texts of the rows in the language in use, also after a change (Part A section 5.1).
    showTranslated(this, [this] {
        m_toggle->setToolTip(tr("Expand/Collapse"));
        header()->headerDataChanged(Qt::Horizontal, 0, header()->count() - 1);
        viewport()->update();
    });
    m_toggle->setIcon(toolbarIcon(QStringLiteral("expand-collapse")));
    m_toggle->setChecked(m_settings.value(m_group + QStringLiteral("/expand-all"), false).toBool());
    connect(m_toggle, &QToolButton::clicked, this, &DeviceView::setExpandAll);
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
    // Each column's own width, kept apart from what Fit columns gives it; then the shares, at first the own widths'.
    // A hidden column reads as 0 wide: it gets its first-start width.
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        const int first = scaledSize(firstWidths[column] > 0 ? firstWidths[column]
                                                             : static_cast<int>(referenceWidths[column] * referenceFactor()));
        m_ownWidths.append(isColumnHidden(column) || top->sectionSize(column) == 0 ? first : top->sectionSize(column));
    }
    const QVariantList ownKept = m_settings.value(m_group + ownWidthsKey).toList();
    if (ownKept.size() == DeviceListModel::ColumnCount) {
        for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
            m_ownWidths[column] = std::max(ownKept.at(column).toInt(), top->minimumSectionSize());
        }
    }
    // A share is a part of the list's width; at first each own width's part of the shown columns' together.
    const QVariantList sharesKept = m_settings.value(m_group + sharesKey).toList();
    int ownShown = 0;
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        ownShown += isColumnHidden(column) ? 0 : m_ownWidths.at(column);
    }
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        m_shares.append(sharesKept.size() == DeviceListModel::ColumnCount
                            ? sharesKept.at(column).toDouble()
                            : double(m_ownWidths.at(column)) / std::max(ownShown, 1));
    }
    connect(top, &QHeaderView::sectionResized, this, &DeviceView::columnDragged);
    viewport()->installEventFilter(this);
    // The icon as large as the scale draws it.
    whenScaled(this, [this] {
        const int side = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
        m_toggle->setIconSize({side, side});
    });
    // While the toggle is on, a device that comes into the list, or gets its first rows, opens; one folded by hand
    // stays folded.
    connect(&m_filter, &QAbstractItemModel::rowsInserted, this, &DeviceView::openNewRows);
    connect(&m_filter, &QAbstractItemModel::modelReset, this, [this] {
        if (m_toggle->isChecked()) {
            expandAll();
        }
    });
    if (m_toggle->isChecked()) {
        expandAll();
    }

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

void DeviceView::setExpandAll(bool on)
{
    m_toggle->setChecked(on);
    m_settings.setValue(m_group + QStringLiteral("/expand-all"), on);
    on ? expandAll() : collapseAll();
}

bool DeviceView::expandsAll() const
{
    return m_toggle->isChecked();
}

void DeviceView::openNewRows(const QModelIndex& parent, int first, int last)
{
    if (!m_toggle->isChecked()) {
        return;
    }
    if (!parent.isValid()) {
        for (int row = first; row <= last; ++row) {
            setExpanded(m_filter.index(row, 0), true);
        }
        return;
    }
    // A device's first rows: it opens; a device that already had rows keeps how it was left.
    if (!parent.parent().isValid() && first == 0 && m_filter.rowCount(parent) == last + 1) {
        setExpanded(parent, true);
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
    fitColumns();
}

void DeviceView::setFitColumns(bool fit)
{
    m_fit = fit;
    // Fitting, the columns never need a scroll bar sideways.
    setHorizontalScrollBarPolicy(fit ? Qt::ScrollBarAlwaysOff : Qt::ScrollBarAsNeeded);
    if (fit) {
        fitColumns();
        return;
    }
    m_fitting = true;
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        header()->resizeSection(column, m_ownWidths.at(column));
    }
    m_fitting = false;
}

void DeviceView::fitColumns()
{
    const int room = viewport()->width();
    if (!m_fit || room <= 0) {
        return;
    }
    QList<int> shown;
    double total = 0;
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        if (!isColumnHidden(column)) {
            shown.append(column);
            total += std::max(m_shares.at(column), 0.0);
        }
    }
    if (shown.isEmpty() || total <= 0) {
        return;
    }
    m_fitting = true;
    int used = 0;
    for (int index = 0; index < shown.size(); ++index) {
        const int column = shown.at(index);
        const int width = index + 1 < shown.size() ? qRound(m_shares.at(column) / total * room) : room - used;
        header()->resizeSection(column, std::max(width, header()->minimumSectionSize()));
        used += header()->sectionSize(column);
    }
    m_fitting = false;
}

void DeviceView::columnDragged(int column, int before, int after)
{
    // A column hidden or shown again changes from or to nothing: not a drag, and its width and share are kept.
    if (m_fitting) {
        return;
    }
    if (before == 0 || after == 0 || isColumnHidden(column)) {
        // The other columns give or take its room once it is hidden or shown.
        QMetaObject::invokeMethod(this, &DeviceView::fitColumns, Qt::QueuedConnection);
        return;
    }
    if (!m_fit) {
        m_ownWidths[column] = after;
        return;
    }
    // The next shown column gives or takes the room. The last column's right edge is the list's own edge, which
    // stays where it is: that column goes back to its share.
    int neighbour = -1;
    for (int each = column + 1; each < DeviceListModel::ColumnCount && neighbour < 0; ++each) {
        neighbour = isColumnHidden(each) ? -1 : each;
    }
    if (neighbour < 0) {
        QMetaObject::invokeMethod(this, &DeviceView::fitColumns, Qt::QueuedConnection);
        return;
    }
    const int least = header()->minimumSectionSize();
    int dragged = after;
    int next = header()->sectionSize(neighbour) - (after - before);
    if (next < least) {
        dragged -= least - next;
        next = least;
    }
    m_fitting = true;
    header()->resizeSection(column, std::max(dragged, least));
    header()->resizeSection(neighbour, next);
    m_fitting = false;
    // The new shares, in parts of the list's width; a hidden column keeps the part it had.
    const double width = std::max(viewport()->width(), 1);
    for (int each = 0; each < DeviceListModel::ColumnCount; ++each) {
        if (!isColumnHidden(each)) {
            m_shares[each] = header()->sectionSize(each) / width;
        }
    }
    keepShares();
}

void DeviceView::keepShares()
{
    QVariantList shares;
    for (const double share : m_shares) {
        shares.append(share);
    }
    m_settings.setValue(m_group + sharesKey, shares);
}

void DeviceView::drawRow(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // A row under a device draws its text from the Name column on; the part before it, with the arrow's indent, is
    // marked as the rest of the row when the row is chosen or under the mouse (the owner, 3 December 2026).
    if (index.parent().isValid()) {
        const int nameAt = header()->sectionViewportPosition(DeviceListModel::Name);
        QStyleOptionViewItem band(option);
        band.rect = QRect(0, option.rect.top(), std::max(nameAt, 0), option.rect.height());
        band.showDecorationSelected = true;
        band.state &= ~(QStyle::State_Selected | QStyle::State_MouseOver);
        if (selectionModel() != nullptr && selectionModel()->isRowSelected(index.row(), index.parent())) {
            band.state |= QStyle::State_Selected;
        }
        const QModelIndex under = indexAt(viewport()->mapFromGlobal(QCursor::pos()));
        if (under.isValid() && under.row() == index.row() && under.parent() == index.parent()) {
            band.state |= QStyle::State_MouseOver;
        }
        if (band.state & (QStyle::State_Selected | QStyle::State_MouseOver)) {
            style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &band, painter, this);
        }
    }
    QTreeView::drawRow(painter, option, index);
}

bool DeviceView::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == viewport() && event->type() == QEvent::Resize) {
        fitColumns();
    }
    return QTreeView::eventFilter(watched, event);
}

void DeviceView::keepColumns()
{
    m_settings.setValue(m_group + QStringLiteral("/columns"), header()->saveState());
    m_settings.setValue(m_group + cellWidenedKey, true);
    QVariantList own;
    for (const int width : m_ownWidths) {
        own.append(width);
    }
    m_settings.setValue(m_group + ownWidthsKey, own);
    keepShares();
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
            fitColumns();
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
    QMimeData* carried = dragged.isEmpty() ? nullptr : model()->mimeData(dragged);
    if (carried == nullptr) {
        return;
    }
    auto* drag = new QDrag(this);
    drag->setMimeData(carried);
    QPoint hotSpot;
    const QPixmap picture = dragPicture(&hotSpot);
    if (!picture.isNull()) {
        drag->setPixmap(picture);
        drag->setHotSpot(hotSpot);
    }
    drag->exec(supportedActions, defaultDropAction());
}

} // namespace chrono_ip_scanner
