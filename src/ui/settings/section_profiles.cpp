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

#include "settings/section_profiles.h"
#include "name_dialog.h"

#include "expand_collapse_header.h"
#include "port_list.h"
#include "service_type.h"
#include "settings/program_scale.h"
#include "settings/pane_splitter.h"
#include "settings/round_button.h"
#include "settings/scan_setup_draft.h"
#include "settings/section_scanning.h"
#include "settings/service_actions.h"
#include "settings/service_details.h"
#include "settings/service_drag.h"
#include "settings/settings_section_registry.h"
#include "toolbar_icon.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDrag>
#include <QFile>
#include <QFileDialog>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QToolTip>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

#include <algorithm>
#include <cmath>
#include <functional>

// --- Version ------------------------------------------------------------
// section_profiles.cpp 1.2.88

// --- Version history ----------------------------------------------------
// v1.2.88: "Profile:" as text, with New, Rename and Delete as icon buttons after the dropdown (the owner's mockup)
// v1.2.86: Opens with the profile last shown here (the owner, 3 December 2026)
// v1.2.85: holdsConversation from the service itself
// v1.2.83: The Conversation column: the chat icon on a service whose conversation the scan holds (the owner, Q98)
// v1.2.82: New starts with nothing ticked (the owner, Q97)
// v1.2.73: Service type shows the type only: a fingerprint is a service with a conversation (D-016)
// v1.1.72: The Windows resources are rows of the list's own groups: deleted, edited (renamed), moved, dragged,
//          exported, sorted and opened like any row; several groups deleted with their rows
// v1.1.70: A click on a group only chooses it; Select and Deselect; Space ticks all or none of the chosen rows; the
//          Windows resources tick as any other group
// v1.1.69: Restore Defaults reads the program's services file; All services a profile like the others; Import
//          before Export; no Restore predefined services, no Predefined group
// v1.1.67: The columns start at the owner's shares, not as wide as their values
// v1.1.66: The name window is our own NameDialog
// v1.1.64: The Profile box 200 pixels wide (the owner)
// v1.1.61: A fingerprint's name in Service type
// v1.0.59: Each column keeps its share of the list at every width and scale; a drag sets and stores the shares
// v1.0.58: The closed pane's strip in the window's margin, following the list
// v1.0.57: The header with Expand/Collapse and Hide unused is the shared ExpandCollapseHeader
// v1.0.56: The round buttons 28 pixels
// v1.0.55: (i) and the three dots as round buttons: a round backdrop under the mouse, an outline while on
// v1.0.54: The three dots as large as (i); Qt's own menu button again, its menu moved inside the window
// v1.0.53: Layout: the top row on the sidebar's top, the list to the Search field's edge, the closed pane's strip
//          and tab, the three dots' menu inside the window
// v1.0.52: Requirement items written as "B10.3.1, item n"
// v1.0.51: hasChanges, for Esc in the Settings window
// v1.0.50: Search finds a number inside port ranges; the info pane with (i)
// v1.0.49: Several rows chosen; Delete, Export and Move to group for them; drag and drop onto a group; the
//          right-click menu; Ctrl+N, Ctrl+Shift+N, Ctrl+G, Enter, Delete and Space
// v1.0.47: Profiles, Services: the profile's menu, the three dots, New, Edit and Delete of the services below
//          the grid; what Settings > Services did comes from ServiceActions
// v1.0.46: Hide unused: a button in a header cell of its own, pressed in while the unused services are hidden
// v1.0.45: The Expand/Collapse button in a header cell of its own, with the dividing line
// v1.0.44: The Expand/Collapse button shows the double-arrow icon
// v1.0.43: Expand/Collapse in the header; full rows chosen; groups remembered open or closed; columns always the
//          list's width; a double-click opens a service in Settings > Services
// v1.0.42: Columns Name, Ports, Protocol and Service type, sorted by a click on a header; groups as full-width
//          rows; Expand all and Collapse all
// v1.0.41: A "–" box goes On, Off and back to its own ticks; Load profile and Save profile
// v1.0.37: Initial release

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<ProfilesSection> registrar(settings_sections::profiles,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Profiles, Services"), 300);

constexpr int keyRole = Qt::UserRole;
constexpr int rankRole = Qt::UserRole + 1; // a top row's place: the order of the groups never changes
constexpr int portRole = Qt::UserRole + 2; // the first port, which Ports sorts by
constexpr int groupRole = Qt::UserRole + 3;
constexpr int activeRole = Qt::UserRole + 4; // a service whose conversation the scan holds: switched on, on TCP

int conversationWidth(const QTreeWidget* tree)
{
    return tree->indentation();
}
enum Column { nameColumn, portsColumn, protocolColumn, typeColumn, conversationColumn, columnCount };
// The columns that share the list's width; Conversation, last, keeps its own, as narrow as the eye's cell.
constexpr int sharedColumns = 4;

// A group with some of its ticks set shows "–" in its tick box (the style itself draws a filled square).
class SomeTickedDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    // A group's row is in bold, as the date groups of a mail program.
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        if (index.data(groupRole).toBool()) {
            option->font.setBold(true);
            option->fontMetrics = QFontMetrics(option->font);
        }
    }

    // A value cut off with "..." shows whole when the pointer rests on it.
    bool helpEvent(QHelpEvent* event, QAbstractItemView* view, const QStyleOptionViewItem& option,
                   const QModelIndex& index) override
    {
        if (event->type() != QEvent::ToolTip) {
            return QStyledItemDelegate::helpEvent(event, view, option, index);
        }
        QStyleOptionViewItem shown = option;
        initStyleOption(&shown, index);
        const QWidget* widget = shown.widget;
        const QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
        const QRect room = style->subElementRect(QStyle::SE_ItemViewItemText, &shown, widget);
        const int margin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, &shown, widget) + 1;
        if (!shown.text.isEmpty() && shown.fontMetrics.horizontalAdvance(shown.text) > room.width() - 2 * margin) {
            QToolTip::showText(event->globalPos(), shown.text, view);
        } else {
            QToolTip::hideText();
        }
        return true;
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        if (index.data(Qt::CheckStateRole).toInt() != Qt::PartiallyChecked) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        QStyleOptionViewItem shown = option;
        initStyleOption(&shown, index);
        shown.checkState = Qt::Unchecked;
        const QWidget* widget = shown.widget;
        QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &shown, painter, widget);
        const QRect box = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &shown, widget);
        QRect dash(0, 0, std::max(box.width() / 2, 3), std::max(box.height() / 7, 2));
        dash.moveCenter(box.center());
        painter->fillRect(dash, shown.palette.text());
    }

    // A click on a group's tick box, or Space on it, goes to the section, which knows the ticks it had (the owner,
    // 1 December 2026); a service's box ticks as usual.
    std::function<void(const QModelIndex&)> groupTicked;

    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option,
                     const QModelIndex& index) override
    {
        const Qt::ItemFlags flags = index.flags();
        if (!groupTicked || !index.model()->hasChildren(index) || !(flags & Qt::ItemIsUserCheckable)
            || !(flags & Qt::ItemIsEnabled)) {
            return QStyledItemDelegate::editorEvent(event, model, option, index);
        }
        const QEvent::Type type = event->type();
        if (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease
            || type == QEvent::MouseButtonDblClick) {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            QStyleOptionViewItem shown = option;
            initStyleOption(&shown, index);
            const QWidget* widget = shown.widget;
            const QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
            const QRect box = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &shown, widget);
            if (mouse->button() != Qt::LeftButton || !box.contains(mouse->position().toPoint())) {
                return false;
            }
            if (type == QEvent::MouseButtonRelease) {
                groupTicked(index);
            }
            return true;
        }
        if (type == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent*>(event)->key();
            if (key == Qt::Key_Space || key == Qt::Key_Select) {
                groupTicked(index);
                return true;
            }
        }
        return false;
    }
};

// The number a line of ports starts with: "8200-8210, 8123" sorts as 8200.
int firstPort(const QString& ports)
{
    int number = 0;
    for (const QChar each : ports.trimmed()) {
        if (!each.isDigit()) {
            break;
        }
        number = number * 10 + each.digitValue();
    }
    return number;
}

// A service's ports and protocols, each line's in the order of its lines: one protocol when they are all the same.
QStringList columns(const ServiceEntry& service)
{
    QStringList ports;
    QStringList protocols;
    for (const PortLine& line : service.lines) {
        ports.append(line.ports.trimmed());
        protocols.append(protocolText(line.protocol));
    }
    protocols.removeDuplicates();
    if (protocols.size() > 1) {
        protocols.clear();
        for (const PortLine& line : service.lines) {
            protocols.append(protocolText(line.protocol));
        }
    }
    const QString separator = QStringLiteral(", ");
    return {service.name, ports.join(separator), protocols.join(separator), typeName(service.type)};
}

// A row of the list. A click on a header sorts the rows inside each group; the top rows keep their own order both
// ways (the owner, 1 December 2026): Windows resources, the groups by name, then the services outside any group.
class ProfileItem : public QTreeWidgetItem
{
public:
    using QTreeWidgetItem::QTreeWidgetItem;

    bool operator<(const QTreeWidgetItem& other) const override
    {
        const QTreeWidget* tree = treeWidget();
        const int column = tree != nullptr ? tree->sortColumn() : nameColumn;
        // Qt turns the order round for a sort the other way; what keeps its order is turned round here too.
        const bool down = tree != nullptr && tree->header()->sortIndicatorOrder() == Qt::DescendingOrder;
        const auto fixed = [down](int mine, int theirs) { return down ? mine > theirs : mine < theirs; };
        if (parent() == nullptr && other.parent() == nullptr) {
            const int mine = data(0, rankRole).toInt();
            const int theirs = other.data(0, rankRole).toInt();
            if (mine != theirs) {
                return fixed(mine, theirs);
            }
        }
        int order = 0;
        if (column == conversationColumn) {
            // The services with a conversation first.
            order = other.data(conversationColumn, activeRole).toInt() - data(conversationColumn, activeRole).toInt();
        } else if (column == portsColumn) {
            const int mine = data(portsColumn, portRole).toInt();
            const int theirs = other.data(portsColumn, portRole).toInt();
            order = mine < theirs ? -1 : (mine > theirs ? 1 : 0);
        } else if (column != nameColumn) {
            order = text(column).localeAwareCompare(other.text(column));
        }
        if (order == 0) {
            // Equal values by name, A to Z, whichever way the column is sorted.
            const int byName = text(nameColumn).localeAwareCompare(other.text(nameColumn));
            return column == nameColumn ? byName < 0 : fixed(byName, 0);
        }
        return order < 0;
    }
};

const QString closedGroupsKey = QStringLiteral("profiles/closed-groups");
const QString hideUnusedKey = QStringLiteral("profiles/hide-unused");
const QString detailsOpenKey = QStringLiteral("profiles/details-open");
const QString detailsWidthKey = QStringLiteral("profiles/details-width"); // in lines of text, so it scales
const QString shownProfileKey = QStringLiteral("profiles/shown"); // the profile last shown here, OK or Cancel

} // namespace

ProfilesSection::ProfilesSection(const SettingsContext& context)
    : m_draft(ScanSetupDraft::shared(context.settings))
    , m_settings(context.settings)
    , m_choice(new QComboBox)
    , m_newProfile(new QToolButton)
    , m_renameProfile(new QToolButton)
    , m_deleteProfile(new QToolButton)
    , m_more(new RoundButton)
    , m_search(new QLineEdit)
    , m_newButton(new QPushButton(tr("New")))
    , m_edit(new QPushButton(tr("Edit...")))
    , m_remove(new QPushButton(tr("Delete")))
    , m_tree(new QTreeWidget)
    , m_note(new QLabel)
    , m_message(new QLabel)
    , m_actions(new ServiceActions(*m_draft, this))
{
    const QStringList closed = m_settings.value(closedGroupsKey).toStringList();
    m_closedGroups = QSet<QString>(closed.cbegin(), closed.cend());
    // Above the grid the profile, below it the services (the owner, 2 December 2026): "Profile:", a short dropdown
    // and the profile's New, Rename and Delete as square icon buttons (the owner's mockup, 3 December 2026), the
    // three dots alone in the upper right corner.
    m_newProfile->setToolTip(tr("New profile..."));
    m_renameProfile->setToolTip(tr("Rename profile..."));
    m_deleteProfile->setToolTip(tr("Delete profile"));
    m_newProfile->setObjectName(QStringLiteral("new-profile"));
    m_renameProfile->setObjectName(QStringLiteral("rename-profile"));
    m_deleteProfile->setObjectName(QStringLiteral("delete-profile"));
    connect(m_newProfile, &QToolButton::clicked, this, &ProfilesSection::askNewProfile);
    connect(m_renameProfile, &QToolButton::clicked, this, &ProfilesSection::askRenameProfile);
    connect(m_deleteProfile, &QToolButton::clicked, this, &ProfilesSection::deleteProfile);
    m_choice->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    auto* moreMenu = new QMenu(m_more);
    moreMenu->addAction(tr("Save profile..."), this, &ProfilesSection::askSaveProfile);
    moreMenu->addAction(tr("Load profile..."), this, &ProfilesSection::askLoadProfile);
    moreMenu->addSeparator();
    // Import first, then Export (the owner); with more than one service chosen, Export only those.
    moreMenu->addAction(tr("Import services..."), m_actions, &ServiceActions::importServices);
    moreMenu->addAction(tr("Export services..."), this, [this] {
        const QStringList chosen = chosenServices();
        m_actions->exportServices(chosen.size() > 1 ? chosen : QStringList());
    });
    // Qt's own menu button, which also takes the hover look away when the menu closes; the menu moves itself as it
    // appears, its right edge on the button's right edge, so it stays inside the window (the owner).
    m_moreMenu = moreMenu;
    m_more->setMenu(moreMenu);
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setAutoRaise(true);
    m_more->setText(QString(QChar(0x22EE))); // ⋮
    m_more->setToolTip(tr("More"));
    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("Profile:")));
    // The dropdown and its three buttons 6 pixels apart (the spacing standard), the buttons square and as high as
    // the dropdown at every scale.
    auto* choiceRow = new QHBoxLayout;
    choiceRow->addWidget(m_choice);
    for (QToolButton* button : {m_newProfile, m_renameProfile, m_deleteProfile}) {
        choiceRow->addWidget(button);
    }
    whenScaled(this, [this, choiceRow] {
        choiceRow->setSpacing(scaledSize(6));
        const int side = m_choice->sizeHint().height();
        for (QToolButton* button : {m_newProfile, m_renameProfile, m_deleteProfile}) {
            button->setFixedSize(side, side);
            button->setIconSize(QSize(scaledSize(16), scaledSize(16)));
        }
    });
    top->addLayout(choiceRow);
    top->addStretch(1);
    // The info pane right of the list (the owner, 2 December 2026): closed the first time, then as it was left.
    m_info = new RoundButton;
    m_info->setCheckable(true);
    m_info->setAutoRaise(true);
    m_info->setToolTip(tr("Details"));
    m_info->setChecked(m_settings.value(detailsOpenKey, false).toBool());
    top->addWidget(m_info);
    top->addWidget(m_more);
    showMoreLarge();
    rows()->addLayout(top);
    // Columns under headers, as a mail program's list (the owner, 1 December 2026).
    auto* header = new ExpandCollapseHeader(m_tree, true);
    m_tree->setHeader(header);
    m_toggle = header->button();
    m_toggle->setToolTip(tr("Expand/Collapse"));
    // Hide unused: the services without a tick out of sight while it is pushed in; kept for the next time (the
    // owner, 1 December 2026).
    m_hideUnused = header->pushCell();
    m_hideUnused->setToolTip(tr("Hide unused"));
    m_hideUnused->setChecked(m_settings.value(hideUnusedKey, false).toBool());
    showIcons();
    m_tree->setColumnCount(columnCount);
    readShares();
    m_tree->setHeaderLabels({tr("Name"), tr("Ports"), tr("Protocol"), tr("Service type"), QString()});
    m_tree->headerItem()->setToolTip(conversationColumn, tr("Conversation"));
    m_tree->header()->setSectionsMovable(false);
    // The columns always fill the list: no column stretches by itself, and there is never a horizontal scroll bar
    // (the owner, 1 December 2026); spreadColumns and showShares keep them so.
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(QHeaderView::Interactive);
    m_tree->header()->setSectionResizeMode(conversationColumn, QHeaderView::Fixed);
    m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tree->setSortingEnabled(true);
    m_tree->sortByColumn(nameColumn, Qt::AscendingOrder);
    m_tree->setExpandsOnDoubleClick(false);
    // A click chooses the whole row: every row is read as one (the owner, 1 December 2026).
    // Several rows at once, with the mouse and the keyboard, as in a file manager (the owner, 2 December 2026); the
    // view's own dragging only keeps a chosen set together on a press, the drag itself is the section's.
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setDragEnabled(true);
    m_tree->setAcceptDrops(true);
    m_tree->setDragDropMode(QAbstractItemView::NoDragDrop);
    m_tree->viewport()->setAcceptDrops(true);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tree->setAllColumnsShowFocus(true);
    auto* delegate = new SomeTickedDelegate(m_tree);
    delegate->groupTicked = [this](const QModelIndex& index) { tickGroup(m_tree->itemFromIndex(index)); };
    m_tree->setItemDelegate(delegate);
    m_details = new QLabel;
    m_details->setObjectName(QStringLiteral("details"));
    m_details->setTextFormat(Qt::RichText);
    m_details->setWordWrap(true);
    m_details->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_details->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    m_details->setMargin(fontMetrics().averageCharWidth());
    auto* pane = new QScrollArea;
    pane->setWidget(m_details);
    pane->setWidgetResizable(true);
    pane->setMinimumWidth(fontMetrics().averageCharWidth() * 14);
    m_split = new PaneSplitter;
    m_split->addWidget(m_tree);
    m_split->addWidget(pane);
    m_pane = pane;
    // While the pane is closed: the strip right of the list, with its tab (the owner's mockup, 2 December 2026).
    m_strip = new ClosedPaneStrip(this);
    connect(m_strip, &ClosedPaneStrip::clicked, this, [this] { m_info->setChecked(true); });
    connect(m_strip, &ClosedPaneStrip::dragged, this, [this](int globalX) {
        const int right = m_split->mapToGlobal(QPoint(m_split->width(), 0)).x();
        const int width = std::clamp(right - globalX, m_pane->minimumWidth(), m_split->width() / 2);
        m_pane->show();
        m_split->setSizes({m_split->width() - width, width});
        if (!m_info->isChecked()) {
            const QSignalBlocker quiet(m_info);
            m_info->setChecked(true);
        }
        placeStrip();
    });
    connect(m_strip, &ClosedPaneStrip::dragEnded, this, [this] {
        m_settings.setValue(detailsWidthKey, double(m_split->sizes().value(1)) / fontMetrics().height());
        m_settings.setValue(detailsOpenKey, true);
        placeStrip();
    });
    m_split->setCollapsible(0, false);
    m_split->setStretchFactor(0, 1);
    m_split->setStretchFactor(1, 0);
    m_split->installEventFilter(this);
    m_split->handle(1)->installEventFilter(this);
    rows()->addWidget(m_split, 1);
    // Below the grid what is done to the services: New asks whether a service or a group.
    auto* newMenu = new QMenu(m_newButton);
    newMenu->addAction(tr("Service..."), this, [this] { m_actions->newService(chosenGroup()); });
    newMenu->addAction(tr("Group..."), m_actions, &ServiceActions::newGroup);
    m_newButton->setMenu(newMenu);
    auto* serviceButtons = new QHBoxLayout;
    serviceButtons->addWidget(m_newButton);
    serviceButtons->addWidget(m_edit);
    serviceButtons->addWidget(m_remove);
    serviceButtons->addSpacing(fontMetrics().horizontalAdvance(QLatin1Char('m')));
    m_search->setPlaceholderText(tr("Search"));
    m_search->setClearButtonEnabled(true);
    serviceButtons->addWidget(m_search, 1);
    rows()->addLayout(serviceButtons);
    m_note->setWordWrap(true);
    rows()->addWidget(m_note);
    m_message->setWordWrap(true);
    m_message->hide();
    rows()->addWidget(m_message);
    fillHeight();

    connect(m_choice, &QComboBox::activated, this, [this] { showProfile(m_choice->currentData().toString()); });
    connect(m_edit, &QPushButton::clicked, this, &ProfilesSection::editChosen);
    connect(m_remove, &QPushButton::clicked, this, &ProfilesSection::deleteChosen);
    connect(m_tree, &QTreeWidget::currentItemChanged, this, &ProfilesSection::showButtons);
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &ProfilesSection::showButtons);
    connect(m_info, &QToolButton::toggled, this, &ProfilesSection::showPane);
    // Dragged shut past its least width: closed, as the button says; dragged wider or narrower: kept.
    connect(m_split, &QSplitter::splitterMoved, this, [this] {
        const int width = m_split->sizes().value(1);
        if (width > 0) {
            m_settings.setValue(detailsWidthKey, double(width) / fontMetrics().height());
        }
        if (m_info->isChecked() != (width > 0)) {
            const QSignalBlocker quiet(m_info);
            m_info->setChecked(width > 0);
            m_settings.setValue(detailsOpenKey, width > 0);
        }
        // Dragged shut: the pane and its handle go out of the way when the mouse is let go (closeDraggedPane); a
        // hidden handle would get no more of the mouse.
    });
    // A profile in the pane shows that profile, the service still chosen.
    connect(m_details, &QLabel::linkActivated, this, [this](const QString& link) {
        if (link.startsWith(QLatin1String("profile:"))) {
            showProfile(link.mid(8));
        }
    });
    connect(m_tree, &QWidget::customContextMenuRequested, this, &ProfilesSection::showRowMenu);
    // Keys for the services, wherever the focus is in the section (the owner, 2 December 2026).
    const auto shortcut = [this](const QKeySequence& keys, auto act) {
        auto* each = new QShortcut(keys, this);
        each->setContext(Qt::WidgetWithChildrenShortcut);
        connect(each, &QShortcut::activated, this, act);
    };
    shortcut(QKeySequence(Qt::CTRL | Qt::Key_N), [this] { m_actions->newService(chosenGroup()); });
    shortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), [this] { m_actions->newGroup(); });
    shortcut(QKeySequence(Qt::CTRL | Qt::Key_G), [this] { m_actions->newGroup(); });
    connect(m_actions, &ServiceActions::choose, this, [this](const QString& key) { chooseRow(key, true); });
    m_dragScrollTimer.setInterval(50);
    connect(&m_dragScrollTimer, &QTimer::timeout, this, [this] {
        if (m_dragScroll == 0) {
            m_dragScrollTimer.stop();
            return;
        }
        QScrollBar* bar = m_tree->verticalScrollBar();
        bar->setValue(bar->value() + m_dragScroll * bar->singleStep());
    });
    connect(m_actions, &ServiceActions::chooseSeveral, this, [this](const QStringList& keys) {
        if (keys.isEmpty()) {
            return;
        }
        chooseRow(keys.first(), true);
        for (QTreeWidgetItemIterator each(m_tree); *each != nullptr; ++each) {
            if (keys.contains((*each)->data(0, keyRole).toString())) {
                (*each)->setHidden(false);
                (*each)->setSelected(true);
            }
        }
    });
    connect(m_actions, &ServiceActions::message, this, [this](const QString& text) {
        m_message->setText(text);
        m_message->setVisible(!text.isEmpty());
    });
    connectList();
}

void ProfilesSection::showMoreLarge()
{
    // The three dots large and bold, so they are seen alone in their corner (the owner's mockup); the button exactly
    // as large as (i) beside it, square (the owner, 2 December 2026), and no taller than the dropdown, so the top
    // row stays on the sidebar's top.
    QFont large = font();
    large.setPointSizeF(large.pointSizeF() * 1.6);
    large.setBold(true);
    m_more->setFont(large);
    // 28 pixels at 100% (the owner, 2 December 2026), never taller than the dropdown beside them.
    const int side = std::min(scaledSize(28), m_choice->sizeHint().height());
    m_info->setFixedSize(side, side);
    m_more->setFixedSize(side, side);
    // The Profile box 200 pixels wide at 100% (the owner, 2 December 2026).
    m_choice->setFixedWidth(scaledSize(200));
}

void ProfilesSection::askNewProfile()
{
    bool ok = false;
    const QString name = NameDialog::ask(this, tr("New profile"), tr("Name of the new profile:"), QString(), &ok);
    if (ok) {
        if (const QString why = addProfile(name); !why.isEmpty()) {
            QMessageBox::warning(this, tr("New profile"), why);
        }
    }
}

void ProfilesSection::askRenameProfile()
{
    bool ok = false;
    const QString name = NameDialog::ask(this, tr("Rename profile"), tr("New name of the profile:"), m_choice->currentText(), &ok);
    if (ok) {
        if (const QString why = renameProfile(name); !why.isEmpty()) {
            QMessageBox::warning(this, tr("Rename profile"), why);
        }
    }
}

void ProfilesSection::askSaveProfile()
{
    {
        const ScanProfile* profile = m_draft->setup().profile(shownProfile());
        // The profile's name as the file's name; a slash in it would make it a folder.
        const QString proposed = profile != nullptr ? QString(profile->name).replace(QLatin1Char('/'), QLatin1Char('-'))
                                                          + QStringLiteral(".json")
                                                    : QString();
        const QString path = QFileDialog::getSaveFileName(this, tr("Save profile"), QDir::home().filePath(proposed),
                                                          tr("JSON files (*.json)"));
        if (path.isEmpty()) {
            return;
        }
        if (const QString why = saveProfileTo(path); !why.isEmpty()) {
            QMessageBox::warning(this, tr("Save profile"), why);
        }
    }
}

void ProfilesSection::askLoadProfile()
{
    {
        const QString path = QFileDialog::getOpenFileName(this, tr("Load profile"), QDir::homePath(),
                                                          tr("JSON files (*.json)"));
        if (path.isEmpty()) {
            return;
        }
        if (const QString why = loadProfileFrom(path); !why.isEmpty()) {
            QMessageBox::warning(this, tr("Load profile"), tr("Nothing was loaded. %1").arg(why));
        }
    }
}

void ProfilesSection::connectList()
{
    connect(m_search, &QLineEdit::textChanged, this, &ProfilesSection::search);
    connect(m_tree->header(), &QHeaderView::sectionResized, this, &ProfilesSection::spreadColumns);
    connect(m_toggle, &QToolButton::clicked, this, &ProfilesSection::toggleGroups);
    connect(m_hideUnused, &QToolButton::toggled, this, [this](bool on) {
        m_settings.setValue(hideUnusedKey, on);
        search(m_search->text());
    });
    // Only the person opens and closes groups for good; a search does it only while it lasts.
    connect(m_tree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* item) { rememberGroup(item, true); });
    connect(m_tree, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* item) {
        // What is folded away is no longer chosen: Delete and Export act only on what the person sees.
        for (int child = 0; child < item->childCount(); ++child) {
            item->child(child)->setSelected(false);
        }
        rememberGroup(item, false);
    });
    // The icon as large as the scale draws it; the columns keep their shares (the owner, 2 December 2026).
    whenScaled(this, [this] {
        const int side = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
        m_toggle->setIconSize({side, side});
        m_hideUnused->setIconSize({side, side});
        showMoreLarge();
        m_columnsFitted = false;
        fitColumns();
    });
    connect(m_tree, &QTreeWidget::itemChanged, this, [this] {
        if (!m_building) {
            // The tick into the profile first, then the pane, whose "In profiles" reads the profiles.
            ticked();
            showDetails();
        }
    });
    m_tree->viewport()->installEventFilter(this);
    // The three dots' menu moves itself inside the window as it appears.
    m_moreMenu->installEventFilter(this);
    m_tree->installEventFilter(this);
    connect(m_draft.get(), &ScanSetupDraft::servicesChanged, this, &ProfilesSection::buildTree);
    connect(m_draft.get(), &ScanSetupDraft::profilesChanged, this, [this] { fillChoice(shownProfile()); });
}

bool ProfilesSection::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_moreMenu && event->type() == QEvent::Show) {
        const QPoint corner = m_more->mapToGlobal(QPoint(m_more->width(), 0));
        m_moreMenu->move(corner.x() - m_moreMenu->width(), m_moreMenu->y());
    }
    // The pane open or closed as it was left, once the list has its width.
    if (watched == m_split && event->type() == QEvent::Resize && !m_paneShown && m_split->width() > 0) {
        m_paneShown = true;
        showPane(m_info->isChecked());
    }
    if (watched == m_split && (event->type() == QEvent::Resize || event->type() == QEvent::Move)) {
        placeStrip();
    }
    // The handle let go with the pane dragged shut: the pane and its handle out of the way, the strip in their place.
    if (watched == m_split->handle(1) && event->type() == QEvent::MouseButtonRelease && m_split->sizes().value(1) == 0) {
        QMetaObject::invokeMethod(this, [this] {
            m_pane->hide();
            placeStrip();
        }, Qt::QueuedConnection);
    }
    if (watched == m_tree && event->type() == QEvent::KeyPress && keyPressed(static_cast<QKeyEvent*>(event))) {
        return true;
    }
    if (dragged(watched, event)) {
        return true;
    }
    // The columns as wide as their values once the list has its width; after that they keep their shares.
    if (watched == m_tree->viewport() && event->type() == QEvent::Resize) {
        if (m_columnsFitted) {
            showShares();
        } else {
            fitColumns();
        }
    }
    if (watched == m_tree && event->type() == QEvent::Show && !m_columnsFitted) {
        fitColumns();
    }
    if (watched == m_tree->viewport() && event->type() == QEvent::MouseButtonDblClick) {
        openServiceAt(static_cast<QMouseEvent*>(event)->position().toPoint());
    }
    // The list has its new colours only when it hears of the theme itself; the section hears of it before.
    if (watched == m_tree && event->type() == QEvent::PaletteChange) {
        shadeGroups();
    }
    if (event->type() != QEvent::MouseButtonPress) {
        return SettingsSection::eventFilter(watched, event);
    }
    // A press anywhere but on the group whose ticks are kept forgets them: a press on any part of the program comes
    // here while they are kept. The window gets every press first; the widget pressed is what counts.
    if (!m_cycleGroup.isEmpty() && qobject_cast<QWidget*>(watched) != nullptr) {
        const QTreeWidgetItem* item = watched == m_tree->viewport()
                                          ? m_tree->itemAt(static_cast<QMouseEvent*>(event)->position().toPoint())
                                          : nullptr;
        if (item == nullptr || item->data(0, keyRole).toString() != m_cycleGroup) {
            forgetCycle();
        }
    }
    return SettingsSection::eventFilter(watched, event);
}

void ProfilesSection::tickGroup(QTreeWidgetItem* group)
{
    if (group == nullptr || group->childCount() == 0) {
        return;
    }
    const QString key = group->data(0, keyRole).toString();
    if (key != m_cycleGroup) {
        forgetCycle();
    }
    // A group with some ticks goes On, Off, and back to those ticks, round and round until something else is
    // clicked; a group that was On or Off only goes On and Off (the owner, 1 December 2026).
    Qt::CheckState next = Qt::Checked;
    if (group->checkState(0) == Qt::PartiallyChecked) {
        m_cycleGroup = key;
        m_cycleTicks.clear();
        for (int at = 0; at < group->childCount(); ++at) {
            m_cycleTicks.insert(group->child(at)->data(0, keyRole).toString(), group->child(at)->checkState(0));
        }
        qApp->installEventFilter(this);
    } else if (group->checkState(0) == Qt::Checked) {
        next = Qt::Unchecked;
    } else if (!m_cycleGroup.isEmpty()) {
        next = Qt::PartiallyChecked;
    }
    m_building = true;
    for (int at = 0; at < group->childCount(); ++at) {
        QTreeWidgetItem* item = group->child(at);
        item->setCheckState(0, next == Qt::PartiallyChecked
                                   ? m_cycleTicks.value(item->data(0, keyRole).toString(), Qt::Unchecked)
                                   : next);
    }
    m_building = false;
    ticked();
}

void ProfilesSection::forgetCycle()
{
    if (!m_cycleGroup.isEmpty()) {
        qApp->removeEventFilter(this);
    }
    m_cycleGroup.clear();
    m_cycleTicks.clear();
}

void ProfilesSection::load()
{
    m_message->clear();
    m_message->hide();
    m_draft->load();
    // The profile last shown here; when it is gone, the main window's (the owner, 3 December 2026).
    const QString shown = m_settings.value(shownProfileKey).toString();
    fillChoice(m_draft->setup().profile(shown) != nullptr ? shown : chosenProfileKey(m_settings));
    // The stored shares again: after Delete stored data there are none, and the columns fit their values anew.
    readShares();
    m_columnsFitted = false;
    fitColumns();
}

void ProfilesSection::apply()
{
    m_draft->save();
}

void ProfilesSection::showDefaults()
{
    // The program's services file overwrites the groups, services and profiles it holds; the rest stays (B10.4).
    if (const QString why = m_actions->restoreDefaults(); !why.isEmpty()) {
        QMessageBox::warning(this, tr("Restore Defaults"), tr("Nothing was restored. %1").arg(why));
        return;
    }
    showProfile(shownProfile());
}

bool ProfilesSection::hasChanges() const
{
    const ScanSetup stored = readScanSetup(m_settings);
    const ScanSetup shown = m_draft->setup();
    return scanSetupFile(shown.services, profilesToJson(shown.profiles))
           != scanSetupFile(stored.services, profilesToJson(stored.profiles));
}

QString ProfilesSection::shownProfile() const
{
    return m_choice->currentData().toString();
}

void ProfilesSection::fillChoice(const QString& select)
{
    m_choice->clear();
    for (const ScanProfile& profile : sortedProfiles(m_draft->profiles())) {
        m_choice->addItem(profile.name, profile.key);
    }
    const int at = m_choice->findData(select);
    m_choice->setCurrentIndex(at >= 0 ? at : m_choice->findData(defaultProfileKey));
    buildTree();
}

void ProfilesSection::showProfile(const QString& key)
{
    const int at = m_choice->findData(key);
    if (at >= 0) {
        m_choice->setCurrentIndex(at);
    }
    // Kept at once, like the open groups: whether Settings closes with OK or Cancel.
    m_settings.setValue(shownProfileKey, shownProfile());
    buildTree();
}

void ProfilesSection::buildTree()
{
    forgetCycle();
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    // The row chosen now stays chosen, if it is still there; a line about an earlier export or import goes.
    const QString chosen = chosenKey();
    m_message->clear();
    m_message->hide();
    m_building = true;
    m_tree->clear();
    // Sorted once, when every row has what it sorts by.
    m_tree->setSortingEnabled(false);
    if (profile == nullptr) {
        m_tree->setSortingEnabled(true);
        m_building = false;
        showButtons();
        return;
    }
    const auto tick = [](QTreeWidgetItem* item, bool on) { item->setCheckState(0, on ? Qt::Checked : Qt::Unchecked); };
    int rank = 0;
    // A group is one row across the whole list, on a grey band (shadeGroups).
    const auto groupItem = [this, &rank](const QString& key, const QString& name) {
        auto* item = new ProfileItem(m_tree, {name});
        item->setData(0, keyRole, key);
        item->setData(0, rankRole, rank++);
        item->setData(0, groupRole, true);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
        item->setFirstColumnSpanned(true);
        return item;
    };
    const auto serviceItem = [&](QTreeWidgetItem* parent, const QString& key, const QStringList& texts, bool on) {
        auto* item = parent != nullptr ? new ProfileItem(parent, texts) : new ProfileItem(m_tree, texts);
        item->setData(0, keyRole, key);
        item->setData(0, rankRole, rank);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable | Qt::ItemNeverHasChildren);
        tick(item, on);
        return item;
    };
    const auto addService = [&](QTreeWidgetItem* parent, const ServiceEntry& service) {
        QTreeWidgetItem* item = serviceItem(parent, service.key, columns(service),
                                            profile->services.contains(service.key));
        item->setData(portsColumn, portRole, service.lines.isEmpty() ? 0 : firstPort(service.lines.first().ports));
        item->setData(conversationColumn, activeRole, service.holdsConversation() ? 1 : 0);
        showConversationIcon(item);
    };
    // A Windows resource is a row like any other; its key in the list carries "#" (the owner, 2 December 2026).
    const auto addResource = [&](QTreeWidgetItem* parent, const ResourceEntry& resource) {
        serviceItem(parent, QLatin1Char('#') + resource.key, {resource.name}, profile->ticksResource(resource.key));
    };
    const ServiceList& list = m_draft->services();
    // The Windows resources' group first, as the program's file has it; the others by name.
    QList<ServiceGroupEntry> groups = list.sortedGroups();
    std::stable_partition(groups.begin(), groups.end(),
                          [](const ServiceGroupEntry& each) { return each.key == resourcesGroupKey; });
    for (const ServiceGroupEntry& group : groups) {
        QTreeWidgetItem* item = groupItem(group.key, group.name);
        for (const ResourceEntry& resource : list.resourcesIn(group.key)) {
            addResource(item, resource);
        }
        for (const ServiceEntry& service : list.servicesIn(group.key)) {
            addService(item, service);
        }
        if (item->childCount() == 0) {
            // A group without services has nothing to tick.
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        }
    }
    // The services outside any group share the last place, and are sorted among themselves.
    for (const ResourceEntry& resource : list.resourcesIn({})) {
        addResource(nullptr, resource);
    }
    for (const ServiceEntry& service : list.servicesIn({})) {
        addService(nullptr, service);
    }
    shadeGroups();
    m_tree->setSortingEnabled(true);
    showRememberedGroups();
    m_note->clear();
    m_note->hide();
    m_building = false;
    search(m_search->text());
    if (!chosen.isEmpty()) {
        chooseRow(chosen, false);
    }
    showButtons();
}

void ProfilesSection::ticked()
{
    QList<ScanProfile> profiles = m_draft->profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.key != shownProfile()) {
            continue;
        }
        QStringList services;
        for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
            QTreeWidgetItem* top = m_tree->topLevelItem(at);
            // A group's ticks are its services'; a service outside any group is its own.
            QList<QTreeWidgetItem*> items;
            for (int child = 0; child < top->childCount(); ++child) {
                items.append(top->child(child));
            }
            if (top->childCount() == 0 && (top->flags() & Qt::ItemIsUserCheckable)) {
                items.append(top);
            }
            for (QTreeWidgetItem* item : items) {
                const QString key = item->data(0, keyRole).toString();
                const bool on = item->checkState(0) == Qt::Checked;
                if (key.startsWith(QLatin1Char('#'))) {
                    profile.tickResource(key.mid(1), on);
                } else if (on && !key.isEmpty()) {
                    services.append(key);
                }
            }
        }
        profile.services = services;
    }
    // The tree stays as it is: only what it shows is kept.
    const QSignalBlocker quiet(m_draft.get());
    m_draft->setProfiles(profiles);
}

void ProfilesSection::search(const QString& text)
{
    forgetCycle();
    const QString wanted = text.trimmed();
    // Every column counts: "3306" finds MySQL; a number also finds the services whose ranges hold it: "8880" finds
    // 8876-8889 (the owner, 2 December 2026).
    bool isNumber = false;
    const uint number = wanted.toUInt(&isNumber);
    const ServiceList& services = m_draft->services();
    const auto holds = [&services, number](const QTreeWidgetItem* item) {
        const ServiceEntry* service = services.service(item->data(0, keyRole).toString());
        for (const PortLine& line : service != nullptr ? service->lines : QList<PortLine>()) {
            for (const PortRange& range : readPortList(line.ports).ranges) {
                if (range.first <= number && number <= range.last) {
                    return true;
                }
            }
        }
        return false;
    };
    const auto matches = [&wanted, &holds, isNumber, number](const QTreeWidgetItem* item) {
        for (int column = 0; column < columnCount; ++column) {
            if (item->text(column).contains(wanted, Qt::CaseInsensitive)) {
                return true;
            }
        }
        return isNumber && number >= 1 && number <= 65535 && holds(item);
    };
    // Hide unused: only what has a tick. A tick taken off later keeps its row until the list is shown again, so a
    // slip of the mouse can be put right at once (the owner, Q78).
    const bool hideUnused = m_hideUnused->isChecked();
    const auto used = [hideUnused](const QTreeWidgetItem* item) {
        return !hideUnused || ((item->flags() & Qt::ItemIsUserCheckable) && item->checkState(0) != Qt::Unchecked);
    };
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* top = m_tree->topLevelItem(at);
        if (top->childCount() == 0) {
            top->setHidden((!wanted.isEmpty() && !matches(top)) || !used(top));
            if (top->isHidden()) {
                top->setSelected(false);
            }
            continue;
        }
        const bool groupMatches = top->text(0).contains(wanted, Qt::CaseInsensitive);
        bool anyShown = false;
        for (int child = 0; child < top->childCount(); ++child) {
            QTreeWidgetItem* item = top->child(child);
            const bool shown = (wanted.isEmpty() || groupMatches || matches(item)) && used(item);
            item->setHidden(!shown);
            // A row out of sight is no longer chosen: Delete and Export act only on what the person sees.
            if (!shown) {
                item->setSelected(false);
            }
            anyShown = anyShown || shown;
        }
        top->setHidden(!anyShown);
        if (!anyShown) {
            top->setSelected(false);
        }
        if (!wanted.isEmpty()) {
            m_searching = true;
            top->setExpanded(anyShown);
            m_searching = false;
        }
    }
    // The search over: every group as the person left it.
    if (wanted.isEmpty()) {
        showRememberedGroups();
    }
}

void ProfilesSection::toggleGroups()
{
    // Only the groups shown: while a search is typed in, the others stay as they are. One closed: all open; all open:
    // all closed.
    QList<QTreeWidgetItem*> groups;
    bool anyClosed = false;
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* top = m_tree->topLevelItem(at);
        if (top->childCount() > 0 && !top->isHidden()) {
            groups.append(top);
            anyClosed = anyClosed || !top->isExpanded();
        }
    }
    for (QTreeWidgetItem* group : groups) {
        group->setExpanded(anyClosed);
    }
}

void ProfilesSection::rememberGroup(QTreeWidgetItem* item, bool open)
{
    if (m_building || m_searching || !item->data(0, groupRole).toBool()) {
        return;
    }
    // Kept as the groups closed: a group never seen, or new, is open.
    const QString key = item->data(0, keyRole).toString();
    if (open) {
        m_closedGroups.remove(key);
    } else {
        m_closedGroups.insert(key);
    }
    QStringList closed(m_closedGroups.cbegin(), m_closedGroups.cend());
    closed.sort();
    m_settings.setValue(closedGroupsKey, closed);
}

void ProfilesSection::showRememberedGroups()
{
    m_searching = true;
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* top = m_tree->topLevelItem(at);
        if (top->data(0, groupRole).toBool()) {
            top->setExpanded(!m_closedGroups.contains(top->data(0, keyRole).toString()));
        }
    }
    m_searching = false;
}

void ProfilesSection::openServiceAt(const QPoint& at)
{
    QTreeWidgetItem* item = m_tree->itemAt(at);
    if (item == nullptr || item->data(0, groupRole).toBool()) {
        return;
    }
    const QString key = item->data(0, keyRole).toString();
    // On the Name, Ports, Protocol or Service type cell; never on the tick box or left of it.
    if (m_tree->columnAt(at.x()) == nameColumn) {
        const int left = m_tree->header()->sectionViewportPosition(nameColumn);
        const int depth = item->parent() != nullptr ? 2 : 1;
        QStyleOptionViewItem option;
        option.initFrom(m_tree);
        option.rect = m_tree->visualItemRect(item);
        option.rect.setLeft(left + depth * m_tree->indentation());
        option.rect.setRight(left + m_tree->columnWidth(nameColumn) - 1);
        option.features = QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDisplay;
        option.text = item->text(nameColumn);
        option.font = m_tree->font();
        const QRect box = m_tree->style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, m_tree);
        if (at.x() <= box.right()) {
            return;
        }
    }
    // After the click is over: the service's window, or a Windows resource's name.
    QMetaObject::invokeMethod(this, [this, key] {
        if (key.startsWith(QLatin1Char('#'))) {
            m_actions->renameResource(key);
        } else {
            m_actions->editService(key);
        }
    }, Qt::QueuedConnection);
}

void ProfilesSection::shadeGroups()
{
    // The text's colour over the list's at a tenth: light grey on white, a lighter grey on the dark theme.
    const QPalette& palette = m_tree->palette();
    const QColor base = palette.color(QPalette::Base);
    const QColor text = palette.color(QPalette::Text);
    constexpr double share = 0.1;
    const QColor band = QColor::fromRgbF(static_cast<float>(base.redF() + (text.redF() - base.redF()) * share),
                                         static_cast<float>(base.greenF() + (text.greenF() - base.greenF()) * share),
                                         static_cast<float>(base.blueF() + (text.blueF() - base.blueF()) * share));
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* top = m_tree->topLevelItem(at);
        if (top->data(0, groupRole).toBool()) {
            top->setBackground(0, band);
        }
    }
}

void ProfilesSection::showIcons()
{
    m_toggle->setIcon(toolbarIcon(QStringLiteral("expand-collapse")));
    m_newProfile->setIcon(toolbarIcon(QStringLiteral("profile-new")));
    m_renameProfile->setIcon(toolbarIcon(QStringLiteral("profile-rename")));
    m_deleteProfile->setIcon(toolbarIcon(QStringLiteral("profile-delete")));
    m_info->setIcon(toolbarIcon(QStringLiteral("about")));
    m_hideUnused->setIcon(toolbarIcon(QStringLiteral("eye")));
    m_tree->headerItem()->setIcon(conversationColumn, toolbarIcon(QStringLiteral("chat")));
    for (QTreeWidgetItem* item : m_tree->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        showConversationIcon(item);
    }
}

void ProfilesSection::showConversationIcon(QTreeWidgetItem* item) const
{
    item->setIcon(conversationColumn, item->data(conversationColumn, activeRole).toInt() == 1
                                          ? toolbarIcon(QStringLiteral("chat"))
                                          : QIcon());
}

void ProfilesSection::fitColumns()
{
    const int room = m_tree->viewport()->width();
    if (!m_tree->isVisible() || room <= 0 || m_tree->topLevelItemCount() == 0) {
        return;
    }
    // Shares there are already (stored, or of an earlier fit) are kept: a new width or scale never changes them.
    if (m_shares[nameColumn] > 0) {
        showShares();
        m_columnsFitted = true;
        return;
    }
    // The first time: the shares the owner measured in his own list (2 December 2026), Name with its two small
    // cells 376, Ports 116, Protocol 94, Service type 149 pixels of 735.
    constexpr double firstShares[sharedColumns] = {376.0 / 735, 116.0 / 735, 94.0 / 735, 149.0 / 735};
    std::copy(std::begin(firstShares), std::end(firstShares), std::begin(m_shares));
    showShares();
    m_columnsFitted = true;
}

void ProfilesSection::setColumns(const int (&widths)[4])
{
    m_fitting = true;
    for (int column = 0; column < sharedColumns; ++column) {
        m_tree->setColumnWidth(column, std::max(widths[column], 0));
    }
    // Qt's least column width is wider than the eye's cell; the other columns keep their own least, their header's.
    m_tree->header()->setMinimumSectionSize(std::min(m_tree->header()->minimumSectionSize(), conversationWidth(m_tree)));
    m_tree->setColumnWidth(conversationColumn, conversationWidth(m_tree));
    m_fitting = false;
    m_room = m_tree->viewport()->width() - conversationWidth(m_tree);
}

void ProfilesSection::spreadColumns(int column, int oldWidth, int newWidth)
{
    Q_UNUSED(oldWidth);
    if (m_fitting || !m_columnsFitted || column >= sharedColumns) {
        return;
    }
    // The person dragged the edge right of column: the columns right of it give or take the difference, the
    // nearest first, none narrower than its header (the owner, 1 December 2026). The last edge is the list's own.
    const QHeaderView* header = m_tree->header();
    int widths[sharedColumns] = {};
    for (int each = 0; each < sharedColumns; ++each) {
        widths[each] = m_tree->columnWidth(each);
    }
    widths[column] = std::max(newWidth, header->sectionSizeHint(column));
    int excess = -m_room;
    for (const int width : widths) {
        excess += width;
    }
    for (int each = column + 1; each < sharedColumns && excess > 0; ++each) {
        const int give = std::min(excess, std::max(widths[each] - header->sectionSizeHint(each), 0));
        widths[each] -= give;
        excess -= give;
    }
    if (excess > 0 || column + 1 == sharedColumns) {
        widths[column] -= excess; // nothing left to take, or the last column: it stops at the list's edge
    } else {
        widths[column + 1] -= excess; // narrower: the next column gets the room
    }
    setColumns(widths);
    // The drag sets the shares, and they are remembered (the owner, 2 December 2026).
    takeShares(widths);
    QVariantList shares;
    for (const double share : m_shares) {
        shares.append(share);
    }
    m_settings.setValue(scan_settings::columnShares, shares);
}

void ProfilesSection::showShares()
{
    // A wider or narrower list, or another scale: the widths follow the shares, never the other way round, so a
    // list too narrow for its columns' least widths loses nothing (the owner's screenshot of 1.0.58).
    const int room = m_tree->viewport()->width() - conversationWidth(m_tree);
    if (room <= 0 || m_shares[nameColumn] <= 0) {
        return;
    }
    int widths[sharedColumns] = {};
    int used = 0;
    for (int column = 0; column + 1 < sharedColumns; ++column) {
        widths[column] = static_cast<int>(std::lround(m_shares[column] * room));
        used += widths[column];
    }
    widths[sharedColumns - 1] = room - used;
    setColumns(widths);
}

void ProfilesSection::takeShares(const int (&widths)[4])
{
    int total = 0;
    for (const int width : widths) {
        total += std::max(width, 0);
    }
    if (total <= 0) {
        return;
    }
    for (int column = 0; column < sharedColumns; ++column) {
        m_shares[column] = double(std::max(widths[column], 0)) / total;
    }
}

void ProfilesSection::readShares()
{
    // The shares of the last drag; anything else in the settings file (missing, damaged, edited by hand) leaves
    // the columns to be fitted to their values.
    const QVariantList stored = m_settings.value(scan_settings::columnShares).toList();
    double shares[sharedColumns] = {};
    double total = 0;
    bool valid = stored.size() == sharedColumns;
    for (int column = 0; valid && column < sharedColumns; ++column) {
        shares[column] = stored.at(column).toDouble(&valid);
        valid = valid && std::isfinite(shares[column]) && shares[column] > 0;
        total += shares[column];
    }
    for (int column = 0; column < sharedColumns; ++column) {
        m_shares[column] = valid ? shares[column] / total : 0;
    }
}

void ProfilesSection::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::PaletteChange) {
        // The theme changed: the icons follow it (the grey of the groups follows the list's own change).
        showIcons();
    }
    SettingsSection::changeEvent(event);
}

void ProfilesSection::showButtons()
{
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    const bool fixed = profile == nullptr || profile->isDefault();
    m_renameProfile->setEnabled(!fixed);
    m_deleteProfile->setEnabled(!fixed);
    // Edit and Delete act on every row, the Windows resources too; Edit on one row only.
    const QString key = chosenKey();
    const bool onSomething = !key.isEmpty();
    const bool several = m_tree->selectedItems().size() > 1;
    m_edit->setEnabled(onSomething && !several);
    m_remove->setEnabled(several ? !chosenServices().isEmpty() || !chosenGroups().isEmpty() : onSomething);
    showDetails();
}

void ProfilesSection::showDetails()
{
    const QPalette& colours = palette();
    const QList<QTreeWidgetItem*> chosen = m_tree->selectedItems();
    const QTreeWidgetItem* item = chosen.size() == 1 ? chosen.first() : nullptr;
    if (chosen.size() > 1) {
        m_details->setText(service_details::ofSeveral(int(chosen.size()), colours));
        return;
    }
    if (item == nullptr) {
        m_details->setText(service_details::ofNothing(colours));
        return;
    }
    const QString key = item->data(0, keyRole).toString();
    if (item->data(0, groupRole).toBool()) {
        int ticked = 0;
        for (int child = 0; child < item->childCount(); ++child) {
            ticked += item->child(child)->checkState(0) == Qt::Checked ? 1 : 0;
        }
        m_details->setText(service_details::ofGroup(item->text(0), item->childCount(), ticked, colours));
        return;
    }
    if (key.startsWith(QLatin1Char('#'))) {
        m_details->setText(service_details::ofResource(item->text(0), colours));
        return;
    }
    if (const ServiceEntry* service = m_draft->services().service(key)) {
        m_details->setText(service_details::ofService(*service, m_draft->services(), m_draft->profiles(), colours));
    }
}

int ProfilesSection::paneWidth() const
{
    // Fairly narrow, not cramped (the owner): first as wide as "Shared folders and printers" and a margin.
    const double lines = m_settings.value(detailsWidthKey, 0.0).toDouble();
    const int first = fontMetrics().horizontalAdvance(tr("Shared folders and printers")) + 4 * fontMetrics().averageCharWidth();
    return lines > 0 ? qRound(lines * fontMetrics().height()) : first;
}

void ProfilesSection::showPane(bool open)
{
    // Closed, the pane is hidden with its handle, so the list runs to the Search field's right edge.
    m_pane->setVisible(open);
    if (open) {
        const int total = m_split->width();
        const int width = std::min(paneWidth(), total / 2);
        m_split->setSizes({total - width, width});
    }
    m_settings.setValue(detailsOpenKey, open);
    placeStrip();
}

void ProfilesSection::placeStrip()
{
    // In the window's margin right of the list (Part A, section 5, item 3), as tall as the list's part in view; only
    // while the pane is closed and this section is shown. A drag from the strip keeps it until the mouse is let go:
    // a hidden widget gets no more of the mouse.
    QWidget* host = window();
    if (host == this) {
        m_strip->hide();
        return;
    }
    if (m_strip->parentWidget() != host) {
        m_strip->setParent(host);
        // The section scrolls inside its page when the window is too small for it: the strip follows the list.
        for (QWidget* up = parentWidget(); up != nullptr; up = up->parentWidget()) {
            if (auto* area = qobject_cast<QScrollArea*>(up)) {
                m_area = area;
                connect(area->verticalScrollBar(), &QScrollBar::valueChanged, this, &ProfilesSection::placeStrip);
                break;
            }
        }
    }
    const bool closed = !m_pane->isVisible() || m_split->sizes().value(1) == 0 || m_strip->isDragging();
    const QRect list(m_split->mapTo(host, QPoint(0, 0)), m_split->size());
    QRect strip(list.right() + 1, list.top(), scaledSize(8), list.height());
    if (m_area != nullptr) {
        // Right of the page, so never over its scroll bar when the section scrolls; without one, right of the list.
        strip.moveLeft(m_area->mapTo(host, QPoint(m_area->width(), 0)).x());
        const QRect view(m_area->viewport()->mapTo(host, QPoint(0, 0)), m_area->viewport()->size());
        strip.setTop(std::max(strip.top(), view.top()));
        strip.setBottom(std::min(strip.bottom(), view.bottom()));
    }
    m_strip->setGeometry(strip);
    m_strip->setVisible(closed && isVisible() && strip.height() > 0);
    m_strip->raise();
}

void ProfilesSection::showEvent(QShowEvent* event)
{
    SettingsSection::showEvent(event);
    placeStrip();
}

void ProfilesSection::hideEvent(QHideEvent* event)
{
    SettingsSection::hideEvent(event);
    placeStrip();
}

QStringList ProfilesSection::chosenServices() const
{
    QStringList keys;
    for (const QTreeWidgetItem* item : m_tree->selectedItems()) {
        const QString key = item->data(0, keyRole).toString();
        if (!item->data(0, groupRole).toBool() && !key.isEmpty()) {
            keys.append(key);
        }
    }
    return keys;
}

QStringList ProfilesSection::chosenGroups() const
{
    QStringList keys;
    for (const QTreeWidgetItem* item : m_tree->selectedItems()) {
        if (item->data(0, groupRole).toBool()) {
            keys.append(item->data(0, keyRole).toString());
        }
    }
    return keys;
}

void ProfilesSection::showRowMenu(const QPoint& at)
{
    QMenu menu(this);
    QMenu* fresh = menu.addMenu(tr("New"));
    fresh->addAction(tr("Service..."), this, [this] { m_actions->newService(chosenGroup()); });
    fresh->addAction(tr("Group..."), m_actions, &ServiceActions::newGroup);
    menu.addAction(tr("Edit..."), this, &ProfilesSection::editChosen)->setEnabled(m_edit->isEnabled());
    menu.addAction(tr("Delete"), this, &ProfilesSection::deleteChosen)->setEnabled(m_remove->isEnabled());
    const QStringList services = chosenServices();
    QMenu* move = menu.addMenu(tr("Move to group"));
    move->setEnabled(!services.isEmpty());
    for (const ServiceGroupEntry& group : m_draft->services().sortedGroups()) {
        // "R&D" stays "R&D", not a shortcut letter.
        move->addAction(QString(group.name).replace(QLatin1Char('&'), QStringLiteral("&&")), this,
                        [this, services, key = group.key] { m_actions->moveServices(services, key); });
    }
    move->addSeparator();
    move->addAction(tr("(No group)"), this, [this, services] { m_actions->moveServices(services, {}); });
    const bool tickable = !tickableChosen().isEmpty();
    menu.addSeparator();
    menu.addAction(tr("Select"), this, [this] { tickChosen(true); })->setEnabled(tickable);
    menu.addAction(tr("Deselect"), this, [this] { tickChosen(false); })->setEnabled(tickable);
    menu.exec(m_tree->viewport()->mapToGlobal(at));
}

QList<QTreeWidgetItem*> ProfilesSection::tickableChosen() const
{
    // A chosen group stands for all its rows; the Windows resources are rows as any other (the owner, 2 December
    // 2026). Only the rows the list shows: a search or Hide unused keeps the others as they are.
    QList<QTreeWidgetItem*> rows;
    const auto take = [&rows](QTreeWidgetItem* item) {
        if (!item->isHidden() && (item->flags() & Qt::ItemIsUserCheckable) && (item->flags() & Qt::ItemIsEnabled)
            && !rows.contains(item)) {
            rows.append(item);
        }
    };
    for (QTreeWidgetItem* item : m_tree->selectedItems()) {
        if (item->childCount() > 0) {
            for (int at = 0; at < item->childCount(); ++at) {
                take(item->child(at));
            }
        } else {
            take(item);
        }
    }
    return rows;
}

void ProfilesSection::tickChosen(bool on)
{
    const QList<QTreeWidgetItem*> rows = tickableChosen();
    if (rows.isEmpty()) {
        return;
    }
    forgetCycle();
    m_building = true;
    for (QTreeWidgetItem* item : rows) {
        item->setCheckState(0, on ? Qt::Checked : Qt::Unchecked);
    }
    m_building = false;
    ticked();
    showDetails();
}

QString ProfilesSection::groupAt(const QPoint& at) const
{
    // A drop on a group's row, or on one of its rows, goes into that group.
    const QTreeWidgetItem* item = m_tree->itemAt(at);
    if (item != nullptr && item->parent() != nullptr) {
        item = item->parent();
    }
    if (item == nullptr || !item->data(0, groupRole).toBool()) {
        return {};
    }
    const QString key = item->data(0, keyRole).toString();
    return key.startsWith(QLatin1Char('#')) ? QString() : key;
}

bool ProfilesSection::keyPressed(QKeyEvent* key)
{
    switch (key->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        editChosen();
        return true;
    case Qt::Key_Delete:
        deleteChosen();
        return true;
    case Qt::Key_Space: {
        // Two or more rows chosen: all ticked when one of them is not, else none (the owner, 2 December 2026). One
        // row keeps its own Space: a group its round of three steps (B10.3.2), a service its tick.
        if (m_tree->selectedItems().size() < 2) {
            return false;
        }
        const QList<QTreeWidgetItem*> rows = tickableChosen();
        if (rows.isEmpty()) {
            return false;
        }
        const bool all = std::all_of(rows.cbegin(), rows.cend(), [](const QTreeWidgetItem* item) {
            return item->checkState(0) == Qt::Checked;
        });
        tickChosen(!all);
        return true;
    }
    default:
        return false;
    }
}

bool ProfilesSection::dragged(QObject* watched, QEvent* event)
{
    if (watched != m_tree->viewport()) {
        return false;
    }
    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        // A drag starts on any service, in one motion as in a file manager: the press chooses it if it was not.
        auto* mouse = static_cast<QMouseEvent*>(event);
        const QTreeWidgetItem* item = m_tree->itemAt(mouse->position().toPoint());
        const bool onService = item != nullptr && !item->data(0, groupRole).toBool();
        m_dragFrom = mouse->button() == Qt::LeftButton && onService ? mouse->position().toPoint() : QPoint(-1, -1);
        return false;
    }
    case QEvent::MouseMove: {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (m_dragFrom.x() < 0 || !(mouse->buttons() & Qt::LeftButton)
            || (mouse->position().toPoint() - m_dragFrom).manhattanLength() < QApplication::startDragDistance()) {
            return m_dragFrom.x() >= 0 && (mouse->buttons() & Qt::LeftButton);
        }
        m_dragFrom = QPoint(-1, -1);
        const QStringList services = chosenServices();
        QList<QTreeWidgetItem*> rows;
        for (QTreeWidgetItem* item : m_tree->selectedItems()) {
            if (services.contains(item->data(0, keyRole).toString())) {
                rows.append(item);
            }
        }
        auto* drag = new QDrag(m_tree);
        drag->setMimeData(service_drag::mimeData(services));
        drag->setPixmap(service_drag::picture(m_tree, rows));
        drag->exec(Qt::MoveAction);
        return true;
    }
    case QEvent::DragEnter:
    case QEvent::DragMove: {
        auto* drag = static_cast<QDragMoveEvent*>(event);
        // Near the top or the bottom edge the list scrolls, so a group out of sight is reached.
        const int edge = m_tree->fontMetrics().height() * 3 / 2;
        const int y = drag->position().toPoint().y();
        m_dragScroll = y < edge ? -1 : (y > m_tree->viewport()->height() - edge ? 1 : 0);
        if (m_dragScroll != 0 && !m_dragScrollTimer.isActive()) {
            m_dragScrollTimer.start();
        }
        // A drag of services is always taken in, or the list would hear nothing more of it; whether it may drop is
        // decided at each place.
        const bool services = !service_drag::keys(drag->mimeData()).isEmpty();
        const bool fits = services && !groupAt(drag->position().toPoint()).isEmpty();
        if (event->type() == QEvent::DragEnter && services) {
            drag->acceptProposedAction();
        } else if (fits) {
            drag->acceptProposedAction();
        } else {
            drag->ignore();
        }
        return true;
    }
    case QEvent::DragLeave:
        m_dragScroll = 0;
        return true;
    case QEvent::Drop: {
        m_dragScroll = 0;
        auto* drop = static_cast<QDropEvent*>(event);
        const QStringList keys = service_drag::keys(drop->mimeData());
        const QString group = groupAt(drop->position().toPoint());
        if (keys.isEmpty() || group.isEmpty()) {
            drop->ignore();
            return true;
        }
        drop->acceptProposedAction();
        // After the drop is over: the list is built again.
        QMetaObject::invokeMethod(this, [this, keys, group] { m_actions->moveServices(keys, group); },
                                  Qt::QueuedConnection);
        return true;
    }
    default:
        return false;
    }
}

QString ProfilesSection::chosenKey() const
{
    const QTreeWidgetItem* item = m_tree->currentItem();
    return item == nullptr ? QString() : item->data(0, keyRole).toString();
}

bool ProfilesSection::chosenIsGroup() const
{
    const QTreeWidgetItem* item = m_tree->currentItem();
    return item != nullptr && item->data(0, groupRole).toBool();
}

QString ProfilesSection::chosenGroup() const
{
    // A new service goes into the group of what is chosen: that group, or the group of the chosen service.
    const QTreeWidgetItem* item = m_tree->currentItem();
    if (item == nullptr) {
        return {};
    }
    if (item->parent() != nullptr) {
        item = item->parent();
    }
    const QString key = item->data(0, groupRole).toBool() ? item->data(0, keyRole).toString() : QString();
    return key.startsWith(QLatin1Char('#')) ? QString() : key;
}

void ProfilesSection::editChosen()
{
    if (m_tree->selectedItems().size() > 1) {
        return;
    }
    const QString key = chosenKey();
    if (key.isEmpty()) {
        return;
    }
    if (chosenIsGroup()) {
        m_actions->renameGroup(key);
    } else if (key.startsWith(QLatin1Char('#'))) {
        m_actions->renameResource(key);
    } else {
        m_actions->editService(key);
    }
}

void ProfilesSection::deleteChosen()
{
    if (m_tree->selectedItems().size() > 1) {
        m_actions->deleteServices(chosenServices(), chosenGroups());
        return;
    }
    const QString key = chosenKey();
    if (key.isEmpty()) {
        return;
    }
    if (chosenIsGroup()) {
        m_actions->deleteGroup(key);
    } else {
        m_actions->deleteService(key);
    }
}

void ProfilesSection::chooseRow(const QString& key, bool reveal)
{
    for (QTreeWidgetItemIterator each(m_tree); *each != nullptr; ++each) {
        if ((*each)->data(0, keyRole).toString() == key) {
            // What the person just added or changed shows, also unticked or not matching the search, until the list
            // is shown again, as a tick taken off does (B10.3.1, item 8). A row hidden for another reason stays hidden.
            if ((*each)->isHidden() || ((*each)->parent() != nullptr && (*each)->parent()->isHidden())) {
                if (!reveal) {
                    return;
                }
                (*each)->setHidden(false);
                if ((*each)->parent() != nullptr) {
                    (*each)->parent()->setHidden(false);
                }
            }
            if ((*each)->parent() != nullptr) {
                (*each)->parent()->setExpanded(true);
            }
            m_tree->setCurrentItem(*each);
            m_tree->scrollToItem(*each);
            return;
        }
    }
}

QString ProfilesSection::nameProblem(const QString& name, const QString& except) const
{
    if (name.trimmed().isEmpty()) {
        return tr("Give the profile a name.");
    }
    for (const ScanProfile& profile : m_draft->profiles()) {
        if (profile.key != except && profile.name.compare(name.trimmed(), Qt::CaseInsensitive) == 0) {
            return tr("There is a profile \"%1\" already.").arg(profile.name);
        }
    }
    return {};
}

QString ProfilesSection::addProfile(const QString& name)
{
    if (const QString why = nameProblem(name, {}); !why.isEmpty()) {
        return why;
    }
    // Nothing ticked: no services and no Windows resources (the owner, Q97, 3 December 2026).
    const ScanProfile profile{.key = newServiceKey(), .name = name.trimmed()};
    QList<ScanProfile> profiles = m_draft->profiles();
    profiles.append(profile);
    m_draft->setProfiles(profiles);
    showProfile(profile.key);
    return {};
}

QString ProfilesSection::renameProfile(const QString& name)
{
    const QString key = shownProfile();
    if (const QString why = nameProblem(name, key); !why.isEmpty()) {
        return why;
    }
    QList<ScanProfile> profiles = m_draft->profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.key == key && !profile.isDefault()) {
            profile.name = name.trimmed();
        }
    }
    m_draft->setProfiles(profiles);
    showProfile(key);
    return {};
}

void ProfilesSection::deleteProfile()
{
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    if (profile == nullptr || profile->isDefault()) {
        return;
    }
    if (QMessageBox::question(this, tr("Profiles"), tr("Delete the profile \"%1\"?").arg(profile->name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    const QString key = profile->key;
    QList<ScanProfile> profiles = m_draft->profiles();
    profiles.removeIf([&key](const ScanProfile& each) { return each.key == key; });
    m_draft->setProfiles(profiles);
    showProfile(defaultProfileKey);
}

QString ProfilesSection::saveProfileTo(const QString& path)
{
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    if (profile == nullptr) {
        return {};
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(profileFile(*profile, m_draft->services())) < 0
        || !file.commit()) {
        return tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    return {};
}

QString ProfilesSection::loadProfileFrom(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    QString why;
    const std::optional<ProfileFile> read = readProfileFile(file.readAll(), &why);
    if (!read) {
        return why;
    }
    // A profile of the same name is replaced only when the person says so.
    QStringList taken;
    for (const ScanProfile& loaded : read->profiles) {
        for (const ScanProfile& mine : m_draft->profiles()) {
            if (mine.name.compare(loaded.name, Qt::CaseInsensitive) == 0) {
                taken.append(mine.name);
            }
        }
    }
    if (!taken.isEmpty()) {
        const QString question = taken.size() == 1
                                     ? tr("A profile named \"%1\" already exists. Replace it?").arg(taken.first())
                                     : tr("The profiles %1 already exist. Replace them?")
                                           .arg(QStringLiteral("\"%1\"").arg(taken.join(QStringLiteral("\", \""))));
        QMessageBox ask(QMessageBox::Question, tr("Load profile"), question, QMessageBox::Cancel, this);
        QPushButton* replace = ask.addButton(tr("Replace"), QMessageBox::AcceptRole);
        ask.setDefaultButton(replace);
        ask.exec();
        if (ask.clickedButton() != replace) {
            return {};
        }
    }
    const qsizetype before = m_draft->services().services.size();
    QString first;
    const ScanSetup loaded = loadProfiles(m_draft->setup(), *read, &first);
    const qsizetype added = loaded.services.services.size() - before;
    m_draft->setServices(loaded.services);
    m_draft->setProfiles(loaded.profiles);
    showProfile(first);
    const QString services = added == 0   ? QString()
                             : added == 1 ? tr("1 service was added to Settings > Services.")
                                          : tr("%1 services were added to Settings > Services.").arg(added);
    m_note->setText(tr("Profile loaded.") + QLatin1Char(' ') + (services.isEmpty() ? QString() : services + QLatin1Char(' '))
                    + tr("OK keeps it; Cancel takes it back."));
    m_note->show();
    return {};
}

} // namespace chrono_ip_scanner
