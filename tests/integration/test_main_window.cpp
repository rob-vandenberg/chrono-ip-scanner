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

#include "app_setup.h"
#include "toolbar_icon.h"
#include "settings/settings_window.h"
#include "c_about_box.h"
#include "device_list_model.h"
#include "device_view.h"
#include "expand_collapse_header.h"
#include "fixed_places.h"
#include "indented_menu_style.h"
#include "main_window.h"
#include "range_box.h"
#include "settings/appearance.h"
#include "settings/info_pane.h"
#include "settings/program_scale.h"
#include "details_pane.h"
#include "settings/pane_splitter.h"

#include <QAbstractProxyModel>
#include <QComboBox>
#include <QMenu>
#include <QMenuBar>
#include <QStyleOptionMenuItem>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QMenuBar>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyleOptionTabWidgetFrame>
#include <QLayout>
#include <QTabBar>
#include <QTableWidget>
#include <QSplitter>
#include <QLabel>
#include <QToolButton>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_main_window.cpp 1.5.161

// --- Version history ----------------------------------------------------
// v1.5.161: The windows are centred by their content (changelist DN)
// v1.5.160: The About box is the shared CAboutBox (changelist DM)
// v1.5.141: The strip stays while the pane is open and closes it when clicked; Ctrl+B (changelist CY)
// v1.5.140: The Details pane opens outward; a wider window goes to it; the size kept without it (changelist CX)
// v1.4.127: The About box is checked once it is centred again after showing (changelist CM)
// v1.3.119: The service names line up, with or without an icon
// v1.2.108: Help > Keyboard shortcuts... in the Help menu
// v1.2.107: The tab pane keeps its left and right frame line at every scale
// v1.2.103: The layered Only ticks: a level filters once a tick right under it is on
// v1.2.102: Only listening covers the rows without a fingerprint; the Favorites list is never filtered
// v1.2.101: The shortcuts of the Show and Only ticks
// v1.2.100: The Only ticks side by side, each adding its own rows
// v1.2.99: Only recognized and Only unrecognized also hide the fingerprint rows of the unticked kind
// v1.2.98: The View menu keeps the program's style, which indents the Only ticks
// v1.2.97: Show alive with the Only ticks under it; silent only when the ports were asked
// v1.2.96: The six Show ticks, the sticky Expand/Collapse toggle, the Profile dropdown of 16 rows
// v1.2.95: No tooltips in the list; the full blue band under a device
// v1.2.92: 12 pixels around the list
// v1.2.91: Fit columns
// v1.2.90: Show unrecognized; the Details pane's (i), strip, handle, Print and Save; its columns
// v1.0.57: The Expand/Collapse button in the lists' header; Status as much wider as its cell; the status icon
//          centred under its word
// v1.0.32: A service row shows its name and port
// v0.0.28: Yes, No and Close carry our own icons too
// v0.0.27: The range box has the focus at the start
// v0.0.26: Every toolbar button but Scan square
// v0.0.25: The dragged rows 30% opaque
// v0.0.24: Results can be dragged onto the Favorites tab
// v0.0.23: Tabs and the Scan word at 50% and 200%; our own OK and Cancel icons
// v0.0.22: The windows open centred on the main window the first time
// v0.0.21: The owner's first-start size and column widths
// v0.0.20: Rows 24 pixels high with the larger row icons (the owner)
// v0.0.19: The owner's lower toolbar buttons; Scan's icon and word in its middle
// v0.0.17: Every toolbar button has a permanent frame
// v0.0.7: The rows under a device
// v0.0.5: Initial release

using namespace chrono_ip_scanner;

namespace {

Device device(const QString& address, DeviceStatus status, const QString& name = {})
{
    Device made;
    made.address = QHostAddress(address);
    made.status = status;
    made.name = name;
    return made;
}

QStringList texts(const QList<QAction*>& actions)
{
    QStringList found;
    for (const QAction* action : actions) {
        found.append(action->isSeparator() ? QStringLiteral("-") : action->text());
    }
    return found;
}

} // namespace

class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void the_menus_are_those_of_the_reference_program();
    void the_toolbar_has_its_buttons_and_tooltips();
    void an_empty_list_greys_what_needs_devices();
    void the_status_bar_counts_alive_dead_and_unknown();
    void the_favorites_tab_greys_the_range_box();
    void show_alive_dead_and_unknown_filter_the_list();
    void search_shows_only_matching_devices();
    void the_ip_column_sorts_by_number();
    void netbios_group_user_and_date_are_hidden_at_first();
    void the_range_box_shows_its_example();
    void a_device_shows_its_services_and_shares_under_it();
    void the_service_names_line_up_with_or_without_an_icon();
    void the_toolbar_buttons_are_the_owners_height_and_scan_is_centred();
    void the_rows_are_the_owners_height_with_larger_icons();
    void the_first_start_has_the_owners_size_and_column_widths();
    void fit_columns_fills_the_list_and_is_remembered();
    void the_list_stands_12_pixels_inside_its_tab();
    void a_chosen_row_under_a_device_is_blue_across_the_whole_row();
    void the_list_shows_no_tooltips();
    void the_windows_open_centred_on_the_main_window_the_first_time();
    void the_tabs_and_the_scan_word_scale_once();
    void the_tab_pane_keeps_its_frame_lines_at_every_scale();
    void ok_and_cancel_carry_our_own_icons();
    void results_can_be_dragged_onto_the_favorites_tab();
    void the_dragged_rows_are_30_percent_opaque();
    void the_range_box_has_the_focus_at_the_start();
    void the_header_button_expands_and_collapses_the_devices_shown();
    void the_status_icon_is_centred_under_its_word();
    void the_details_columns_are_resizable_and_remembered();
    void the_only_ticks_narrow_show_alive();
    void the_show_and_only_ticks_have_their_shortcuts();
    void the_view_menu_keeps_the_program_style_and_indents_the_only_ticks();
    void the_profile_dropdown_shows_16_rows();
    void the_details_pane_opens_from_the_i_the_strip_and_the_menu();
    void the_print_and_save_buttons_stand_on_the_tab_bar();

private:
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestMainWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(*m_settings, *m_appearance);
}

void TestMainWindow::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestMainWindow::the_menus_are_those_of_the_reference_program()
{
    const QList<QAction*> menus = m_window->menuBar()->actions();
    QCOMPARE(texts(menus), QStringList({"&File", "&View", "&Settings", "&Help"}));
    QCOMPARE(texts(menus.at(0)->menu()->actions()),
             QStringList({"Scan from file...", "-", "Load favorites...", "Save as...", "-", "Print preview...",
                          "Print...", "-", "Exit"}));
    QCOMPARE(texts(menus.at(1)->menu()->actions()),
             QStringList({"Expand all", "Collapse all", "-", "Show alive", "Only listening", "Only recognized", "Only unrecognized", "Only silent",
                          "Show dead", "Show unknown", "-",
                          "Show miscellaneous toolbar", "Show action toolbar", "-", "Lock toolbars", "Fit columns", "-",
                          "Show the Details pane"}));
    QCOMPARE(texts(menus.at(2)->menu()->actions()), QStringList({"Options..."}));
    QCOMPARE(texts(menus.at(3)->menu()->actions()), QStringList({"Open the support page", "Keyboard shortcuts...", "About..."}));
    const MainActions& a = m_window->actions();
    QCOMPARE(a.saveAs->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_S));
    QCOMPARE(a.print->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_P));
    QCOMPARE(a.exit->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_F4));
    QCOMPARE(a.about->shortcut(), QKeySequence(Qt::Key_F1));
    // At the first start: Show alive and Show dead, no Only tick.
    QVERIFY(a.showAlive->isChecked() && a.showDead->isChecked() && !a.showUnknown->isChecked());
    for (QAction* only : {a.onlyListening, a.onlyRecognized, a.onlyUnrecognized, a.onlySilent}) {
        QVERIFY(!only->isChecked());
    }
    QVERIFY(a.lockToolbars->isChecked());
}

void TestMainWindow::the_toolbar_has_its_buttons_and_tooltips()
{
    QCOMPARE(texts(m_window->miscToolbar()->actions()),
             QStringList({"Scan", "Pause", "-", "IP", "C", "-", "Expand all", "Collapse all", "-"}));
    QCOMPARE(m_window->actions().subnetThis->toolTip(), QStringLiteral("Subnet of this machine will be scanned"));
    QCOMPARE(m_window->actions().subnetClassC->toolTip(), QStringLiteral("Subnet of class \"C\" will be scanned"));
    QCOMPARE(texts(m_window->actionToolbar()->actions()),
             QStringList({"Explore", "HTTP", "HTTPS", "FTP", "RDP", "Wake-On-LAN"}));
    QVERIFY(m_window->actionToolbar()->isHidden());
    QVERIFY(!m_window->actions().pause->isEnabled());
    // Every toolbar button keeps its button frame, not only under the mouse (Q25).
    for (QToolBar* bar : {m_window->miscToolbar(), m_window->actionToolbar()}) {
        for (QAction* action : bar->actions()) {
            if (auto* button = qobject_cast<QToolButton*>(bar->widgetForAction(action))) {
                QVERIFY2(!button->autoRaise(), qPrintable(action->text()));
            }
        }
    }
}

void TestMainWindow::an_empty_list_greys_what_needs_devices()
{
    const MainActions& a = m_window->actions();
    for (QAction* action : {a.saveAs, a.printPreview, a.print, a.expandAll, a.collapseAll}) {
        QVERIFY2(!action->isEnabled(), qPrintable(action->text()));
    }
    m_window->results().putDevice(device(QStringLiteral("192.0.2.5"), DeviceStatus::Alive));
    for (QAction* action : {a.saveAs, a.printPreview, a.print, a.expandAll, a.collapseAll}) {
        QVERIFY2(action->isEnabled(), qPrintable(action->text()));
    }
}

void TestMainWindow::the_status_bar_counts_alive_dead_and_unknown()
{
    QCOMPARE(m_window->statusText(), QStringLiteral("0 alive, 0 dead, 0 unknown"));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.5"), DeviceStatus::Alive));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.6"), DeviceStatus::Alive));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.7"), DeviceStatus::Unknown));
    QCOMPARE(m_window->statusText(), QStringLiteral("2 alive, 0 dead, 1 unknown"));
}

void TestMainWindow::the_favorites_tab_greys_the_range_box()
{
    m_window->rangeBox()->setText(QStringLiteral("192.0.2.1-254"));
    m_window->tabs()->setCurrentIndex(1);
    QVERIFY(!m_window->rangeBox()->isEnabled());
    QCOMPARE(m_window->rangeBox()->placeholderText(), QStringLiteral("Favorites list will be scanned"));
    m_window->tabs()->setCurrentIndex(0);
    QVERIFY(m_window->rangeBox()->isEnabled());
    QCOMPARE(m_window->rangeBox()->text(), QStringLiteral("192.0.2.1-254"));
}

void TestMainWindow::show_alive_dead_and_unknown_filter_the_list()
{
    m_window->results().putDevice(device(QStringLiteral("192.0.2.5"), DeviceStatus::Alive));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.6"), DeviceStatus::Dead));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.7"), DeviceStatus::Unknown));
    QAbstractItemModel* shown = m_window->currentView()->model();
    QCOMPARE(shown->rowCount(), 2);
    m_window->actions().showUnknown->setChecked(true);
    QCOMPARE(shown->rowCount(), 3);
    m_window->actions().showAlive->setChecked(false);
    QCOMPARE(shown->rowCount(), 2);
    QCOMPARE(m_settings->value(QStringLiteral("view/show-alive")).toBool(), false);
}

void TestMainWindow::search_shows_only_matching_devices()
{
    m_window->results().putDevice(device(QStringLiteral("192.0.2.5"), DeviceStatus::Alive, QStringLiteral("printer")));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.6"), DeviceStatus::Alive, QStringLiteral("laptop")));
    m_window->searchBox()->setText(QStringLiteral("LAP"));
    QAbstractItemModel* shown = m_window->currentView()->model();
    QCOMPARE(shown->rowCount(), 1);
    QCOMPARE(shown->index(0, DeviceListModel::Name).data().toString(), QStringLiteral("laptop"));
    m_window->searchBox()->clear();
    QCOMPARE(shown->rowCount(), 2);
}

void TestMainWindow::the_ip_column_sorts_by_number()
{
    for (const char* address : {"192.0.2.100", "192.0.2.9", "192.0.2.20"}) {
        m_window->results().putDevice(device(QLatin1String(address), DeviceStatus::Alive));
    }
    QAbstractItemModel* shown = m_window->currentView()->model();
    QCOMPARE(shown->index(0, DeviceListModel::Ip).data().toString(), QStringLiteral("192.0.2.9"));
    QCOMPARE(shown->index(1, DeviceListModel::Ip).data().toString(), QStringLiteral("192.0.2.20"));
    QCOMPARE(shown->index(2, DeviceListModel::Ip).data().toString(), QStringLiteral("192.0.2.100"));
}

void TestMainWindow::netbios_group_user_and_date_are_hidden_at_first()
{
    DeviceView* view = m_window->currentView();
    QVERIFY(view->isColumnHidden(DeviceListModel::NetbiosGroup));
    QVERIFY(view->isColumnHidden(DeviceListModel::User));
    QVERIFY(view->isColumnHidden(DeviceListModel::Date));
    for (const int shown : {DeviceListModel::Status, DeviceListModel::Name, DeviceListModel::Ip,
                            DeviceListModel::Manufacturer, DeviceListModel::Mac, DeviceListModel::Comments}) {
        QVERIFY(!view->isColumnHidden(shown));
    }
}

void TestMainWindow::the_range_box_shows_its_example()
{
    QCOMPARE(m_window->rangeBox()->example(), QStringLiteral("Example: 192.0.2.1-100, 192.0.2.200"));
}

void TestMainWindow::a_device_shows_its_services_and_shares_under_it()
{
    Device server = device(QStringLiteral("192.0.2.11"), DeviceStatus::Alive, QStringLiteral("storage-box"));
    server.services = {{.kind = DeviceService::Kind::Http, .port = 80, .banner = QStringLiteral("Apache/2")},
                       {.kind = DeviceService::Kind::Https, .port = 443, .banner = {}}};
    server.shares = {{.name = QStringLiteral("Pictures"), .isPrinter = false, .remark = {}}};
    m_window->results().putDevice(server);
    QAbstractItemModel* shown = m_window->currentView()->model();
    const QModelIndex row = shown->index(0, 0);
    QCOMPARE(shown->rowCount(row), 3);
    QCOMPARE(shown->index(0, 0, row).data().toString(), QStringLiteral("HTTP (80), Apache/2"));
    QCOMPARE(shown->index(1, 0, row).data().toString(), QStringLiteral("HTTPS (443)"));
    QCOMPARE(shown->index(2, 0, row).data().toString(), QStringLiteral("Pictures"));
    QVERIFY(m_window->currentView()->isFirstColumnSpanned(0, row));
}

void TestMainWindow::the_service_names_line_up_with_or_without_an_icon()
{
    // HTTP has an icon of its own, SSH has none: both names start at the same place, at every program scale.
    Device server = device(QStringLiteral("192.0.2.12"), DeviceStatus::Alive, QStringLiteral("web-box"));
    server.services = {{.kind = DeviceService::Kind::Http, .port = 80, .banner = {}},
                       {.kind = DeviceService::Kind::Ssh, .port = 22, .banner = {}}};
    m_window->results().putDevice(server);
    DeviceView* view = m_window->currentView();
    const QModelIndex row = view->model()->index(0, 0);
    // Where the style puts a row's text, measured as the list's delegate lays the row out: the icon at its own size.
    const auto textStart = [view](const QModelIndex& index) {
        QStyleOptionViewItem option;
        option.initFrom(view);
        option.rect = QRect(0, 0, 400, view->sizeHintForRow(0));
        option.features = QStyleOptionViewItem::HasDisplay | QStyleOptionViewItem::HasDecoration;
        option.text = index.data().toString();
        option.icon = index.data(Qt::DecorationRole).value<QIcon>();
        option.decorationSize = option.icon.actualSize(view->iconSize());
        return view->style()->subElementRect(QStyle::SE_ItemViewItemText, &option, view).left();
    };
    for (const int percent : {100, 150}) {
        m_appearance->setScale(percent);
        const QModelIndex http = view->model()->index(0, 0, row);
        const QModelIndex ssh = view->model()->index(1, 0, row);
        QCOMPARE(view->iconSize(), QSize(scaledSize(21), scaledSize(21)));
        QCOMPARE(textStart(ssh), textStart(http));
    }
    m_appearance->setScale(100);
}

void TestMainWindow::the_toolbar_buttons_are_the_owners_height_and_scan_is_centred()
{
    m_appearance->setTheme(Theme::Light);
    QToolBar* bar = m_window->miscToolbar();
    for (QAction* action : bar->actions()) {
        if (QWidget* button = bar->widgetForAction(action); button != nullptr && !action->isSeparator()) {
            // 31 reference pixels: 24 lower than the reference's 47 at desktop text of 11 points (the owner).
            QCOMPARE(button->height(), placedSize(31));
            // Every button but Scan is square (the owner).
            if (action != m_window->actions().scan) {
                QCOMPARE(button->width(), button->height());
            }
        }
    }
    // The Scan button's icon and word stand in its middle: as much room on their left as on their right.
    auto* scan = qobject_cast<QToolButton*>(bar->widgetForAction(m_window->actions().scan));
    const QImage drawn = scan->grab().toImage();
    const QColor face = drawn.pixelColor(drawn.width() / 2, 2);
    int first = drawn.width();
    int last = -1;
    for (int x = 3; x < drawn.width() - 3; ++x) {
        for (int y = 3; y < drawn.height() - 3; ++y) {
            const QColor seen = drawn.pixelColor(x, y);
            if (std::abs(seen.lightness() - face.lightness()) > 60) {
                first = std::min(first, x);
                last = std::max(last, x);
            }
        }
    }
    QVERIFY(last > first);
    // The Scan icon's triangle starts 6 of its 24 grid pixels in (art/icons-*/scan.svg): blank inside the icon, not
    // room beside it.
    const int iconBlank = scan->iconSize().width() * 6 / 24;
    const int leftRoom = first - iconBlank;
    const int rightRoom = drawn.width() - 1 - last;
    QVERIFY2(std::abs(leftRoom - rightRoom) <= 4, qPrintable(QStringLiteral("left %1, right %2").arg(leftRoom).arg(rightRoom)));
    m_appearance->setTheme(Theme::System);
}

void TestMainWindow::the_rows_are_the_owners_height_with_larger_icons()
{
    // The owner's row height, 24 pixels at 100%, and the row icons' box of 21, so the drawn monitor stands about as
    // high as the reference program's icon.
    m_window->results().putDevice(device(QStringLiteral("192.0.2.5"), DeviceStatus::Alive, QStringLiteral("nas")));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.6"), DeviceStatus::Alive));
    DeviceView* view = m_window->currentView();
    QCOMPARE(view->iconSize(), QSize(scaledSize(21), scaledSize(21)));
    QCOMPARE(view->sizeHintForRow(0), scaledSize(24));
}

void TestMainWindow::the_first_start_has_the_owners_size_and_column_widths()
{
    // The owner's screenshot of 0.0.20: the window 1092 by 697 and the shown columns' widths, in the program's
    // pixels at 100%; the Favorites tab starts alike.
    QCOMPARE(m_window->size(), QSize(scaledSize(1092), scaledSize(697)));
    const QList<std::pair<int, int>> widths = {{DeviceListModel::Status, 70},       {DeviceListModel::Name, 165},
                                               {DeviceListModel::Ip, 120},          {DeviceListModel::Manufacturer, 325},
                                               {DeviceListModel::Mac, 150},         {DeviceListModel::Comments, 200}};
    // Fit columns is ticked at the first start; unticked, the columns have the owner's own widths.
    QVERIFY(m_window->actions().fitColumns->isChecked());
    m_window->actions().fitColumns->setChecked(false);
    for (const int tab : {0, 1}) {
        m_window->tabs()->setCurrentIndex(tab);
        auto* top = qobject_cast<ExpandCollapseHeader*>(m_window->currentView()->header());
        QVERIFY(top != nullptr);
        for (const auto& [column, width] : widths) {
            // Status as much wider as the Expand/Collapse cell (B6, item 10).
            const int cell = column == DeviceListModel::Status ? top->cellsWidth() : 0;
            QCOMPARE(top->sectionSize(column), scaledSize(width) + cell);
        }
    }
    // Ticked, those widths are the columns' shares of the list, which they fill.
    m_window->tabs()->setCurrentIndex(0);
    m_window->actions().fitColumns->setChecked(true);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    DeviceView* view = m_window->currentView();
    auto* top = qobject_cast<ExpandCollapseHeader*>(view->header());
    double owned = 0;
    int filled = 0;
    for (const auto& [column, width] : widths) {
        owned += scaledSize(width) + (column == DeviceListModel::Status ? top->cellsWidth() : 0);
        filled += top->sectionSize(column);
    }
    QCOMPARE(filled, view->viewport()->width());
    for (const auto& [column, width] : widths) {
        const double own = scaledSize(width) + (column == DeviceListModel::Status ? top->cellsWidth() : 0);
        QVERIFY(std::abs(top->sectionSize(column) - own / owned * filled) <= 2);
    }
    m_window->hide();
}

void TestMainWindow::fit_columns_fills_the_list_and_is_remembered()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    DeviceView* view = m_window->currentView();
    QHeaderView* top = view->header();
    const auto filled = [view, top] {
        int sum = 0;
        for (int column = 0; column < top->count(); ++column) {
            sum += view->isColumnHidden(column) ? 0 : top->sectionSize(column);
        }
        return sum;
    };
    // Ticked: no scroll bar sideways, the list filled, also after the window changes size.
    QCOMPARE(view->horizontalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
    QCOMPARE(filled(), view->viewport()->width());
    const double nameShare = double(top->sectionSize(DeviceListModel::Name)) / view->viewport()->width();
    m_window->resize(m_window->width() + 200, m_window->height());
    QTRY_COMPARE(filled(), view->viewport()->width());
    QVERIFY(std::abs(double(top->sectionSize(DeviceListModel::Name)) / view->viewport()->width() - nameShare) < 0.01);
    // A dragged edge: the next column gives the room, the list stays filled, and the shares are kept.
    const int ip = top->sectionSize(DeviceListModel::Ip);
    top->resizeSection(DeviceListModel::Name, top->sectionSize(DeviceListModel::Name) + 40);
    QCOMPARE(top->sectionSize(DeviceListModel::Ip), ip - 40);
    QCOMPARE(filled(), view->viewport()->width());
    QVERIFY(!m_settings->value(QStringLiteral("results/shares")).toList().isEmpty());
    // A column hidden at the first start comes at its first width's share when shown (User, 0.0.20's 90 pixels).
    view->setUserAndDateAvailable(true);
    view->setColumnHidden(DeviceListModel::User, false);
    QTRY_COMPARE(filled(), view->viewport()->width());
    QVERIFY2(top->sectionSize(DeviceListModel::User) > 3 * top->minimumSectionSize(),
             qPrintable(QString::number(top->sectionSize(DeviceListModel::User))));
    view->setColumnHidden(DeviceListModel::User, true);
    QTRY_COMPARE(filled(), view->viewport()->width());
    // The last column's right edge is the list's edge: dragged, it goes back.
    const int comments = top->sectionSize(DeviceListModel::Comments);
    top->resizeSection(DeviceListModel::Comments, comments + 50);
    QTRY_COMPARE(top->sectionSize(DeviceListModel::Comments), comments);
    QCOMPARE(filled(), view->viewport()->width());
    // A column hidden and shown again comes back at its share, and the others keep theirs.
    const int name = top->sectionSize(DeviceListModel::Name);
    const int manufacturer = top->sectionSize(DeviceListModel::Manufacturer);
    view->setColumnHidden(DeviceListModel::Manufacturer, true);
    QTRY_COMPARE(filled(), view->viewport()->width());
    view->setColumnHidden(DeviceListModel::Manufacturer, false);
    QTRY_COMPARE(filled(), view->viewport()->width());
    QVERIFY(std::abs(top->sectionSize(DeviceListModel::Manufacturer) - manufacturer) <= 2);
    QVERIFY(std::abs(top->sectionSize(DeviceListModel::Name) - name) <= 2);
    // Unticked: the own widths and the scroll bar as needed; the tick is remembered.
    m_window->actions().fitColumns->setChecked(false);
    QCOMPARE(view->horizontalScrollBarPolicy(), Qt::ScrollBarAsNeeded);
    QCOMPARE(top->sectionSize(DeviceListModel::Name), scaledSize(165));
    QCOMPARE(m_settings->value(QStringLiteral("view/fit-columns")).toBool(), false);
    m_window->hide();
}

void TestMainWindow::the_windows_open_centred_on_the_main_window_the_first_time()
{
    // Nothing stored yet: the Settings window and the About box open with their content centred on the main window's
    // content; the title bars and frames are not measured (changelist DN).
    m_window->move(40, 30);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    const QPoint middle = m_window->geometry().center();
    QWidget* settings = m_window->showSettings();
    QTRY_VERIFY2((settings->geometry().center() - middle).manhattanLength() <= 2,
                 qPrintable(QStringLiteral("settings at %1,%2 (%3 by %4), main window's middle %5,%6")
                                .arg(settings->x()).arg(settings->y()).arg(settings->width()).arg(settings->height())
                                .arg(middle.x()).arg(middle.y())));
    settings->close();
    QWidget* about = m_window->showAbout();
    QTRY_VERIFY2((about->geometry().center() - middle).manhattanLength() <= 2,
                 qPrintable(QStringLiteral("about at %1,%2 (%3 by %4), main window's middle %5,%6")
                                .arg(about->x()).arg(about->y()).arg(about->width()).arg(about->height())
                                .arg(middle.x()).arg(middle.y())));
    about->close();
}

void TestMainWindow::the_tabs_and_the_scan_word_scale_once()
{
    for (const int scale : {50, 200}) {
        m_appearance->setScale(scale);
        MainWindow window(*m_settings, *m_appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        // The tab bar gets the height it asks for: it was scaled a second time, half at 50% and double at 200%.
        QTabBar* bar = window.tabs()->tabBar();
        QVERIFY2(std::abs(bar->height() - bar->sizeHint().height()) <= 1,
                 qPrintable(QStringLiteral("%1%: %2 of %3").arg(scale).arg(bar->height()).arg(bar->sizeHint().height())));
        // The word beside the Scan icon is drawn in full: shortened, its ink was about two thirds as wide.
        auto* scan = qobject_cast<QToolButton*>(window.miscToolbar()->widgetForAction(window.actions().scan));
        const QImage drawn = scan->grab().toImage();
        const QColor face = drawn.pixelColor(drawn.width() / 2, 4);
        int first = drawn.width();
        int last = -1;
        for (int x = 4; x < drawn.width() - 4; ++x) {
            for (int y = 4; y < drawn.height() - 4; ++y) {
                if (std::abs(drawn.pixelColor(x, y).lightness() - face.lightness()) > 60) {
                    first = std::min(first, x);
                    last = std::max(last, x);
                }
            }
        }
        const int needed = scan->iconSize().width() * 18 / 24 + 4 + scan->fontMetrics().horizontalAdvance(scan->text());
        QVERIFY2(last - first + 1 >= needed * 85 / 100,
                 qPrintable(QStringLiteral("%1%: ink %2 of %3").arg(scale).arg(last - first + 1).arg(needed)));
    }
    m_appearance->setScale(100);
}

// The tab pane's left and right frame line, on one row halfway down the pane: the first and the last pixel that
// differ from the pane's face, with their colours.
struct PaneFrame
{
    int left = -1;
    int right = -1;
    QColor leftColour;
    QColor rightColour;
};

static PaneFrame paneFrameOf(QTabWidget& tabs)
{
    const QImage drawn = tabs.grab().toImage();
    const int y = tabs.tabBar()->height() + (drawn.height() - tabs.tabBar()->height()) / 2;
    const QColor face = drawn.pixelColor(drawn.width() / 2, tabs.tabBar()->height() + 4);
    const auto differs = [&](int x) {
        const QColor colour = drawn.pixelColor(x, y);
        return std::abs(colour.red() - face.red()) + std::abs(colour.green() - face.green())
                   + std::abs(colour.blue() - face.blue())
               > 12;
    };
    PaneFrame frame;
    for (int x = 0; x < 20 && frame.left < 0; ++x) {
        if (differs(x)) {
            frame.left = x;
            frame.leftColour = drawn.pixelColor(x, y);
        }
    }
    for (int x = drawn.width() - 1; x >= drawn.width() - 20 && frame.right < 0; --x) {
        if (differs(x)) {
            frame.right = drawn.width() - 1 - x;
            frame.rightColour = drawn.pixelColor(x, y);
        }
    }
    return frame;
}

static bool sameColour(const QColor& one, const QColor& other)
{
    return std::abs(one.red() - other.red()) <= 8 && std::abs(one.green() - other.green()) <= 8
           && std::abs(one.blue() - other.blue()) <= 8;
}

void TestMainWindow::the_tab_pane_keeps_its_frame_lines_at_every_scale()
{
    // The style draws at 100% into a painter scaled by the program's scale: at a screen ratio of 1 a frame line
    // fell between two pixels, and was blended or cut off at 85, 90 and 95%.
    PaneFrame atFullSize;
    for (const int scale : {100, 80, 85, 90, 95, 105, 110, 115}) {
        m_appearance->setScale(scale);
        MainWindow window(*m_settings, *m_appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const PaneFrame frame = paneFrameOf(*window.tabs());
        if (scale == 100) {
            atFullSize = frame;
            QVERIFY(frame.left >= 0 && frame.right >= 0);
            continue;
        }
        const QString what = QStringLiteral("%1%: left at %2 (%3), right at %4 (%5); at 100%: %6 (%7), %8 (%9)")
                                 .arg(scale)
                                 .arg(frame.left)
                                 .arg(frame.leftColour.name())
                                 .arg(frame.right)
                                 .arg(frame.rightColour.name())
                                 .arg(atFullSize.left)
                                 .arg(atFullSize.leftColour.name())
                                 .arg(atFullSize.right)
                                 .arg(atFullSize.rightColour.name());
        QVERIFY2(frame.left == atFullSize.left && sameColour(frame.leftColour, atFullSize.leftColour),
                 qPrintable(what));
        QVERIFY2(frame.right == atFullSize.right && sameColour(frame.rightColour, atFullSize.rightColour),
                 qPrintable(what));
    }
    m_appearance->setScale(100);
}

void TestMainWindow::ok_and_cancel_carry_our_own_icons()
{
    // The desktop's icons are coloured for the desktop's theme and could not be seen on a light window.
    for (const Theme theme : {Theme::Light, Theme::Dark}) {
        m_appearance->setTheme(theme);
        const QStyle* style = QApplication::style();
        QCOMPARE(style->standardIcon(QStyle::SP_DialogOkButton).pixmap(16).toImage(),
                 toolbarIcon(QStringLiteral("ok")).pixmap(16).toImage());
        QCOMPARE(style->standardIcon(QStyle::SP_DialogCancelButton).pixmap(16).toImage(),
                 toolbarIcon(QStringLiteral("cancel")).pixmap(16).toImage());
        QCOMPARE(style->standardIcon(QStyle::SP_DialogYesButton).pixmap(16).toImage(),
                 toolbarIcon(QStringLiteral("ok")).pixmap(16).toImage());
        QCOMPARE(style->standardIcon(QStyle::SP_DialogNoButton).pixmap(16).toImage(),
                 toolbarIcon(QStringLiteral("cancel")).pixmap(16).toImage());
        QCOMPARE(style->standardIcon(QStyle::SP_DialogCloseButton).pixmap(16).toImage(),
                 toolbarIcon(QStringLiteral("close")).pixmap(16).toImage());
    }
    m_appearance->setTheme(Theme::System);
}

void TestMainWindow::results_can_be_dragged_onto_the_favorites_tab()
{
    // B7.5: the selected results are dragged onto the Favorites tab itself and copied there.
    Device server = device(QStringLiteral("192.0.2.11"), DeviceStatus::Alive, QStringLiteral("storage-box"));
    server.services = {{.kind = DeviceService::Kind::Http, .port = 80, .banner = {}}};
    m_window->results().putDevice(server);
    m_window->results().putDevice(device(QStringLiteral("192.0.2.12"), DeviceStatus::Alive));
    m_window->tabs()->setCurrentIndex(0);
    DeviceView* results = m_window->currentView();
    QAbstractItemModel* shown = results->model();
    // A device can be dragged, a row under it cannot; only the Results list is dragged from.
    QVERIFY(shown->flags(shown->index(0, 0)).testFlag(Qt::ItemIsDragEnabled));
    QVERIFY(!shown->flags(shown->index(0, 0, shown->index(0, 0))).testFlag(Qt::ItemIsDragEnabled));
    QVERIFY(results->dragEnabled());
    m_window->tabs()->setCurrentIndex(1);
    QVERIFY(!m_window->currentView()->dragEnabled());
    m_window->tabs()->setCurrentIndex(0);
    // The tabs take drops, but only of a drag that comes from the Results list.
    QTabBar* bar = m_window->tabs()->tabBar();
    QVERIFY(bar->acceptDrops());
    QMimeData data;
    data.setData(QStringLiteral("application/x-qabstractitemmodeldatalist"), QByteArray());
    QDragEnterEvent stranger(bar->tabRect(1).center(), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(bar, &stranger);
    QVERIFY(!stranger.isAccepted());
    // The drop adds what Add to favorites adds: both selected devices once, also when dropped a second time.
    results->selectAll();
    m_window->actions().addToFavorites->trigger();
    m_window->actions().addToFavorites->trigger();
    QCOMPARE(m_window->favorites().rowCount(), 2);
    QCOMPARE(m_window->tabs()->currentIndex(), 0);
}

void TestMainWindow::the_dragged_rows_are_30_percent_opaque()
{
    // B7.5: the place to drop shows through the dragged rows, as in the reference program.
    m_window->results().putDevice(device(QStringLiteral("192.0.2.11"), DeviceStatus::Alive));
    m_window->results().putDevice(device(QStringLiteral("192.0.2.12"), DeviceStatus::Alive));
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    DeviceView* results = m_window->currentView();
    results->selectAll();
    const QImage picture = results->dragPicture(nullptr).toImage();
    QVERIFY(!picture.isNull());
    QCOMPARE(picture.height(), 2 * results->visualRect(results->model()->index(0, 0)).height());
    int opaque = 0;
    for (int x = 0; x < picture.width(); ++x) {
        opaque = std::max(opaque, qAlpha(picture.pixel(x, picture.height() / 2)));
    }
    // 30% of 255, give or take the rounding of the painter.
    QVERIFY2(std::abs(opaque - 77) <= 2, qPrintable(QString::number(opaque)));
    // Rows between the selected ones that are not selected are left out of the picture.
    m_window->results().putDevice(device(QStringLiteral("192.0.2.13"), DeviceStatus::Alive));
    QAbstractItemModel* shown = results->model();
    results->selectionModel()->select(shown->index(0, 0), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    results->selectionModel()->select(shown->index(2, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
    const QImage apart = results->dragPicture(nullptr).toImage();
    const int rowHeight = results->visualRect(shown->index(0, 0)).height();
    QCOMPARE(apart.height(), 3 * rowHeight);
    int between = 0;
    for (int x = 0; x < apart.width(); ++x) {
        between = std::max(between, qAlpha(apart.pixel(x, rowHeight + rowHeight / 2)));
    }
    QCOMPARE(between, 0);
}

void TestMainWindow::the_range_box_has_the_focus_at_the_start()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    QCOMPARE(m_window->focusWidget(), static_cast<QWidget*>(m_window->rangeBox()));
}

void TestMainWindow::the_header_button_expands_and_collapses_the_devices_shown()
{
    for (const int tab : {0, 1}) {
        m_window->tabs()->setCurrentIndex(tab);
        QToolButton* button = m_window->currentView()->expandCollapseButton();
        QCOMPARE(button->toolTip(), QStringLiteral("Expand/Collapse"));
        // A sticky toggle, off at the first start, and clickable with an empty list.
        QVERIFY(button->isCheckable());
        QVERIFY(!button->isChecked());
        QVERIFY(button->isEnabled());
    }
    m_window->tabs()->setCurrentIndex(0);
    DeviceView* view = m_window->currentView();
    QToolButton* button = view->expandCollapseButton();
    const auto withService = [](const QString& address, const QString& name) {
        Device one = device(address, DeviceStatus::Alive, name);
        one.services = {{.name = QStringLiteral("HTTP"), .kind = DeviceService::Kind::Http, .port = 80, .banner = {}}};
        return one;
    };
    m_window->results().putDevice(withService(QStringLiteral("192.0.2.6"), QStringLiteral("printer")));
    QAbstractItemModel* shown = view->model();
    const auto opened = [&] {
        QStringList names;
        for (int row = 0; row < shown->rowCount(); ++row) {
            const QModelIndex at = shown->index(row, 0);
            if (view->isExpanded(at)) {
                names.append(shown->index(row, DeviceListModel::Name).data().toString());
            }
        }
        return names;
    };
    // On: every device opens, and a device that comes later opens too.
    button->click();
    QVERIFY(button->isChecked());
    QCOMPARE(opened(), QStringList({QStringLiteral("printer")}));
    m_window->results().putDevice(withService(QStringLiteral("192.0.2.7"), QStringLiteral("laptop")));
    QCOMPARE(opened(), QStringList({QStringLiteral("printer"), QStringLiteral("laptop")}));
    // A device that gets its first rows later opens then.
    m_window->results().putDevice(device(QStringLiteral("192.0.2.8"), DeviceStatus::Alive, QStringLiteral("nas")));
    m_window->results().putDevice(withService(QStringLiteral("192.0.2.8"), QStringLiteral("nas")));
    QCOMPARE(opened(), QStringList({QStringLiteral("printer"), QStringLiteral("laptop"), QStringLiteral("nas")}));
    // Folded by hand: only that device; the toggle stays on.
    view->setExpanded(shown->index(0, 0), false);
    QVERIFY(button->isChecked());
    QCOMPARE(opened(), QStringList({QStringLiteral("laptop"), QStringLiteral("nas")}));
    // Remembered per list.
    QCOMPARE(m_settings->value(QStringLiteral("results/expand-all")).toBool(), true);
    QVERIFY(!m_settings->value(QStringLiteral("favorites/expand-all"), false).toBool());
    // Off: every device closes.
    button->click();
    QVERIFY(!button->isChecked());
    QCOMPARE(opened(), QStringList());
    // View > Expand all and Collapse all set the toggle.
    m_window->actions().expandAll->trigger();
    QVERIFY(button->isChecked());
    QCOMPARE(opened().size(), 3);
    m_window->actions().collapseAll->trigger();
    QVERIFY(!button->isChecked());
    QCOMPARE(opened(), QStringList());
    view->setExpandAll(true);

    // The Status column is widened once: kept widths from now on already hold the cell.
    view->keepColumns();
    const int status = view->header()->sectionSize(DeviceListModel::Status);
    m_window.reset();
    m_window = std::make_unique<MainWindow>(*m_settings, *m_appearance);
    QCOMPARE(m_window->currentView()->header()->sectionSize(DeviceListModel::Status), status);
    // The toggle is remembered after a restart.
    QVERIFY(m_window->currentView()->expandsAll());
}

void TestMainWindow::the_status_icon_is_centred_under_its_word()
{
    m_window->results().putDevice(device(QStringLiteral("192.0.2.5"), DeviceStatus::Alive, QStringLiteral("plain")));
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    DeviceView* view = m_window->currentView();
    view->clearSelection();
    view->setCurrentIndex({});
    auto* top = qobject_cast<ExpandCollapseHeader*>(view->header());
    QVERIFY(top != nullptr);
    // The word Status is centred in the part of the section right of the button's cell.
    const int left = top->sectionViewportPosition(DeviceListModel::Status) + top->cellsWidth();
    const double wordMiddle = left + (top->sectionSize(DeviceListModel::Status) - top->cellsWidth()) / 2.0;
    // The icon's drawn pixels: whatever differs from the cell's own background.
    const QRect cell = view->visualRect(view->model()->index(0, DeviceListModel::Status));
    const QImage picture = view->viewport()->grab().toImage();
    const QColor background = picture.pixelColor(cell.right() - 1, cell.center().y());
    int first = -1;
    int last = -1;
    for (int x = cell.left(); x <= cell.right(); ++x) {
        for (int y = cell.top(); y <= cell.bottom(); ++y) {
            const QColor here = picture.pixelColor(x, y);
            if (std::abs(here.red() - background.red()) + std::abs(here.green() - background.green())
                    + std::abs(here.blue() - background.blue()) > 60) {
                first = first < 0 ? x : first;
                last = x;
                break;
            }
        }
    }
    QVERIFY(first >= 0);
    QVERIFY2(std::abs((first + last) / 2.0 - wordMiddle) <= 1.0,
             qPrintable(QStringLiteral("icon %1-%2, word middle %3").arg(first).arg(last).arg(wordMiddle)));
}

void TestMainWindow::the_details_columns_are_resizable_and_remembered()
{
    Device server = device(QStringLiteral("192.0.2.15"), DeviceStatus::Alive, QStringLiteral("homeassistant"));
    server.services = {{.kind = DeviceService::Kind::Http, .port = 8123, .banner = QStringLiteral("Home Assistant")}};
    m_window->results().putDevice(server);
    m_window->actions().showDetails->setChecked(true);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    m_window->currentView()->setCurrentIndex(m_window->currentView()->model()->index(0, 0));
    auto* table = m_window->detailsPane()->findChild<QTableWidget*>();
    QVERIFY(table != nullptr);
    auto* name = qobject_cast<QLabel*>(table->cellWidget(0, 0));
    QVERIFY(name != nullptr);
    // The Service column shows its whole name at first (it was as narrow as its header).
    QVERIFY2(table->columnWidth(0) >= name->sizeHint().width(), qPrintable(QString::number(table->columnWidth(0))));
    QCOMPARE(table->horizontalHeader()->sectionResizeMode(0), QHeaderView::Interactive);
    QCOMPARE(table->horizontalHeader()->sectionResizeMode(1), QHeaderView::Interactive);
    // A width the person gives it is kept, for the next device too.
    table->horizontalHeader()->resizeSection(0, 150);
    QVERIFY(m_settings->value(QStringLiteral("view/details-service-width")).toDouble() > 0);
    m_window->currentView()->clearSelection();
    m_window->currentView()->setCurrentIndex(m_window->currentView()->model()->index(0, 0));
    QVERIFY(std::abs(table->columnWidth(0) - 150) <= 1);
    m_window->hide();
}

void TestMainWindow::the_only_ticks_narrow_show_alive()
{
    // A profile that asks port 25 with the Exim fingerprint, and port 80 plain.
    const auto smtp = [](const QString& recognized, const QString& unrecognized) {
        return DeviceService{.kind = DeviceService::Kind::Other, .port = 25, .banner = {}, .recognized = recognized,
                             .unrecognized = unrecognized};
    };
    const DeviceService web{.kind = DeviceService::Kind::Http, .port = 80, .banner = QStringLiteral("Apache/2")};
    Device exim = device(QStringLiteral("192.0.2.20"), DeviceStatus::Alive);
    exim.services = {smtp(QStringLiteral("Exim"), {}), web};
    Device postfix = device(QStringLiteral("192.0.2.21"), DeviceStatus::Alive);
    postfix.services = {smtp({}, QStringLiteral("Exim"))};
    Device webOnly = device(QStringLiteral("192.0.2.22"), DeviceStatus::Alive);
    webOnly.services = {web};
    // Ports asked, none answered: silent. A Quick result (ports not asked) is neither listening nor silent.
    Device silent = device(QStringLiteral("192.0.2.23"), DeviceStatus::Alive);
    silent.portsAsked = true;
    Device quick = device(QStringLiteral("192.0.2.24"), DeviceStatus::Alive);
    for (const Device& each : {exim, postfix, webOnly, silent, quick}) {
        m_window->results().putDevice(each);
    }
    const MainActions& a = m_window->actions();
    QAbstractItemModel* shown = m_window->currentView()->model();
    const auto addresses = [shown] {
        QStringList found;
        for (int row = 0; row < shown->rowCount(); ++row) {
            found.append(shown->index(row, DeviceListModel::Ip).data().toString().section(QLatin1Char('.'), 3));
        }
        return found;
    };
    const auto rows = [shown](int row) { return shown->rowCount(shown->index(row, 0)); };
    // Show alive alone: every device that answered, the Quick one too, with all its rows.
    QCOMPARE(addresses(), QStringList({"20", "21", "22", "23", "24"}));
    QCOMPARE(rows(0), 2);
    // Only listening alone: every open port, fingerprint rows too.
    a.onlyListening->setChecked(true);
    QCOMPARE(addresses(), QStringList({"20", "21", "22"}));
    QCOMPARE(rows(0), 2);
    // Only recognized: only the Exim rows; the plain row and the row that was not recognized go.
    a.onlyRecognized->setChecked(true);
    QCOMPARE(addresses(), QStringList({"20"}));
    QCOMPARE(rows(0), 1);
    // Every SMTP server, Exim or not: recognized and unrecognized, still no plain row.
    a.onlyUnrecognized->setChecked(true);
    QCOMPARE(addresses(), QStringList({"20", "21"}));
    QCOMPARE(rows(0), 1);
    // Only the servers that are not Exim.
    a.onlyRecognized->setChecked(false);
    QCOMPARE(addresses(), QStringList({"21"}));
    // Both fingerprint ticks off: every open port again.
    a.onlyUnrecognized->setChecked(false);
    QCOMPARE(addresses(), QStringList({"20", "21", "22"}));
    // Unticking Only listening unticks the ticks under it; Only recognized ticks Only listening again.
    a.onlyRecognized->setChecked(true);
    a.onlyListening->setChecked(false);
    QVERIFY(!a.onlyRecognized->isChecked() && !a.onlyUnrecognized->isChecked());
    QCOMPARE(addresses(), QStringList({"20", "21", "22", "23", "24"}));
    a.onlyRecognized->setChecked(true);
    QVERIFY(a.onlyListening->isChecked());
    a.onlyRecognized->setChecked(false);
    a.onlyListening->setChecked(false);
    // Only silent: asked, nothing answered; never the Quick one.
    a.onlySilent->setChecked(true);
    QCOMPARE(addresses(), QStringList({"23"}));
    // With Only listening: every device that was asked; the Quick one stays out.
    a.onlyListening->setChecked(true);
    QCOMPARE(addresses(), QStringList({"20", "21", "22", "23"}));
    a.onlyRecognized->setChecked(true);
    QCOMPARE(addresses(), QStringList({"20", "23"}));
    QCOMPARE(m_settings->value(QStringLiteral("view/only-silent")).toBool(), true);
    // The Favorites list is never filtered: every favorite, with all its rows.
    m_window->addToFavorites({exim, quick});
    m_window->tabs()->setCurrentIndex(1);
    QAbstractItemModel* favorites = m_window->currentView()->model();
    QCOMPARE(favorites->rowCount(), 2);
    QCOMPARE(favorites->rowCount(favorites->index(0, 0)), 2);
    m_window->tabs()->setCurrentIndex(0);
    // Show alive off unticks every Only tick; an Only tick ticks Show alive again. Nothing is greyed.
    a.showAlive->setChecked(false);
    QCOMPARE(addresses(), QStringList());
    QVERIFY(!a.onlySilent->isChecked() && !a.onlyRecognized->isChecked());
    a.onlyUnrecognized->setChecked(true);
    QVERIFY(a.showAlive->isChecked() && a.onlyListening->isChecked());
    QCOMPARE(addresses(), QStringList({"21"}));
    for (QAction* each : {a.showAlive, a.onlyListening, a.onlyRecognized, a.onlyUnrecognized, a.onlySilent}) {
        QVERIFY(each->isEnabled());
    }
    // The status bar counts devices as before.
    QCOMPARE(m_window->statusText(), QStringLiteral("5 alive, 0 dead, 0 unknown"));
}

void TestMainWindow::the_show_and_only_ticks_have_their_shortcuts()
{
    const MainActions& a = m_window->actions();
    const std::pair<QAction*, QString> keys[] = {
        {a.showAlive, QStringLiteral("Ctrl+Shift+A")},      {a.onlyListening, QStringLiteral("Ctrl+Shift+L")},
        {a.onlyRecognized, QStringLiteral("Ctrl+Shift+R")}, {a.onlyUnrecognized, QStringLiteral("Ctrl+Shift+U")},
        {a.onlySilent, QStringLiteral("Ctrl+Shift+S")},     {a.showDead, QStringLiteral("Ctrl+Shift+D")},
        {a.showUnknown, QStringLiteral("Alt+Shift+U")}};
    for (const auto& [action, text] : keys) {
        QCOMPARE(action->shortcut(), QKeySequence(text));
    }
    // Pressed, a shortcut toggles its tick as a click does: Only recognized ticks Show alive with it.
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    m_window->activateWindow();
    a.showAlive->setChecked(false);
    QTest::keyClick(m_window.get(), Qt::Key_R, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(a.onlyRecognized->isChecked() && a.showAlive->isChecked());
    QTest::keyClick(m_window.get(), Qt::Key_U, Qt::AltModifier | Qt::ShiftModifier);
    QVERIFY(a.showUnknown->isChecked());
}

void TestMainWindow::the_view_menu_keeps_the_program_style_and_indents_the_only_ticks()
{
    // With the program's own style the tick boxes keep their outline on a dark desktop, and the menu scales.
    QMenu* view = m_window->menuBar()->actions().at(1)->menu();
    QCOMPARE(view->style(), QApplication::style());
    view->adjustSize();
    const MainActions& a = m_window->actions();
    const int step = view->style()->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, view)
                     + view->style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, view);
    const std::pair<QAction*, int> levels[] = {{a.showAlive, 0}, {a.onlyListening, 1}, {a.onlyRecognized, 2},
                                               {a.onlyUnrecognized, 2}, {a.onlySilent, 1}};
    for (const auto& [action, level] : levels) {
        QStyleOptionMenuItem item;
        item.rect = view->actionGeometry(action);
        QStyleOptionMenuItem moved;
        QCOMPARE(indentedMenuItem(*view->style(), &item, view, &moved), level > 0);
        if (level > 0) {
            QCOMPARE(moved.rect.left(), item.rect.left() + level * step);
        }
    }
}

void TestMainWindow::the_profile_dropdown_shows_16_rows()
{
    QCOMPARE(m_window->profileBox()->maxVisibleItems(), 16);
}

void TestMainWindow::the_details_pane_opens_from_the_i_the_strip_and_the_menu()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    auto* info = m_window->findChild<QToolButton*>(QStringLiteral("details"));
    QVERIFY(info != nullptr);
    QVERIFY(!info->isChecked());
    QVERIFY(m_window->detailsPane()->isHidden());
    // Closed: the strip in the margin right of the list, which keeps its width.
    ClosedPaneStrip* strip = nullptr;
    for (ClosedPaneStrip* each : m_window->findChildren<ClosedPaneStrip*>()) {
        if (each->isVisible()) {
            strip = each;
        }
    }
    QVERIFY(strip != nullptr);
    auto* split = qobject_cast<QSplitter*>(m_window->currentView()->parentWidget());
    QVERIFY(split != nullptr);
    const auto place = [this](QWidget* widget) { return QRect(widget->mapTo(m_window.get(), QPoint(0, 0)), widget->size()); };
    QCOMPARE(place(strip).left(), place(split).right() + 1);
    QVERIFY(place(strip).right() < place(m_window->tabs()).right());
    // (i) opens it outward, and View > Show the Details pane follows: the window grows by the pane and its handle, the
    // list keeps its width (the owner, changelist CX).
    m_window->resize(scaledSize(500), m_window->height());
    QTRY_COMPARE(m_window->width(), scaledSize(500));
    const int windowBefore = m_window->width();
    const int listBefore = split->width();
    info->click();
    QVERIFY(!m_window->detailsPane()->isHidden());
    QVERIFY(m_window->actions().showDetails->isChecked());
    // The strip stays, right of the pane in the window's margin (the owner, changelist CY).
    QTRY_VERIFY(strip->isVisible());
    QTRY_COMPARE(m_window->width(), windowBefore + split->sizes().value(1) + split->handleWidth());
    QCOMPARE(place(strip).left(), place(split).right() + 1);
    QCOMPARE(split->sizes().value(0), listBefore);
    // A narrower window takes from the pane; the list keeps its width.
    const int paneBefore = split->sizes().value(1);
    m_window->resize(m_window->width() - 20, m_window->height());
    QTRY_COMPARE(split->sizes().value(1), paneBefore - 20);
    QCOMPARE(split->sizes().value(0), listBefore);
    // Its size is kept without the pane (the owner, Q267): keepPlaces stores what the pane adds.
    QTRY_COMPARE(InfoPane::extraWidth(m_window.get()), paneBefore - 20 + split->handleWidth());
    m_window->resize(m_window->width() + 20, m_window->height());
    QTRY_COMPARE(split->sizes().value(1), paneBefore);
    // The menu closes it again, narrower by the pane: the list as wide as before; the strip opens it.
    m_window->actions().showDetails->setChecked(false);
    QVERIFY(!info->isChecked());
    QTRY_VERIFY(strip->isVisible());
    QTRY_COMPARE(m_window->width(), windowBefore);
    QCOMPARE(split->width(), listBefore);
    QTest::mouseClick(strip, Qt::LeftButton, {}, QPoint(1, strip->height() / 2));
    QTRY_VERIFY(split->sizes().value(1) > 0);
    QVERIFY(m_window->actions().showDetails->isChecked());
    QVERIFY(m_settings->value(QStringLiteral("view/show-details")).toBool());
    // The next click on the strip closes it; Ctrl+B is its key (the owner, changelist CY).
    QTest::mouseClick(strip, Qt::LeftButton, {}, QPoint(1, strip->height() / 2));
    QTRY_VERIFY(!m_window->actions().showDetails->isChecked());
    QCOMPARE(m_window->actions().showDetails->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_B));
    m_window->actions().showDetails->trigger();
    QTRY_VERIFY(split->sizes().value(1) > 0);
    // Its handle sets the width, which is kept.
    QSplitterHandle* handle = split->handle(1);
    const QPoint middle(handle->width() / 2, handle->height() / 2);
    QTest::mousePress(handle, Qt::LeftButton, {}, middle);
    QTest::mouseMove(handle, middle - QPoint(40, 0));
    QTest::mouseRelease(handle, Qt::LeftButton, {}, middle - QPoint(40, 0));
    QVERIFY(m_settings->value(QStringLiteral("view/details-width")).toDouble() > 0);
    m_window->hide();
}

void TestMainWindow::the_print_and_save_buttons_stand_on_the_tab_bar()
{
    QWidget* corner = m_window->tabs()->cornerWidget(Qt::TopRightCorner);
    QVERIFY(corner != nullptr);
    QToolButton* print = nullptr;
    QToolButton* save = nullptr;
    for (QToolButton* each : corner->findChildren<QToolButton*>()) {
        if (each->toolTip() == QStringLiteral("Print")) {
            print = each;
        } else if (each->toolTip() == QStringLiteral("Save")) {
            save = each;
        }
    }
    auto* info = corner->findChild<QToolButton*>(QStringLiteral("details"));
    QVERIFY(print != nullptr && save != nullptr && info != nullptr);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    // Hidden while the pane is hidden; then Print, Save and (i), from left to right.
    QVERIFY(!print->isVisible());
    QVERIFY(!save->isVisible());
    info->click();
    QVERIFY(print->isVisible());
    QVERIFY(save->isVisible());
    QVERIFY(print->x() < save->x());
    QVERIFY(save->x() < info->x());
    // Usable only while the pane shows a device; the pane itself holds no buttons any more.
    QVERIFY(!print->isEnabled());
    m_window->results().putDevice(device(QStringLiteral("192.0.2.30"), DeviceStatus::Alive));
    m_window->currentView()->setCurrentIndex(m_window->currentView()->model()->index(0, 0));
    QVERIFY(print->isEnabled());
    QVERIFY(m_window->detailsPane()->findChildren<QToolButton*>().isEmpty());
    m_window->hide();
}

void TestMainWindow::the_list_stands_12_pixels_inside_its_tab()
{
    // From the tab page's frame line to the list's frame line, 12 pixels on every side (the owner, 3 December 2026),
    // at 100% and at 200%.
    for (const int scale : {100, 200}) {
        m_appearance->setScale(scale);
        MainWindow window(*m_settings, *m_appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTabWidget* tabs = window.tabs();
        const QRect pane = window.tabPane();
        const int line = tabs->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, tabs);
        auto* split = window.currentView()->parentWidget();
        const QRect list(split->mapTo(tabs, QPoint(0, 0)), split->size());
        QCOMPARE(list.left() - (pane.left() + line), scaledSize(12));
        QCOMPARE(list.top() - (pane.top() + line), scaledSize(12));
        QCOMPARE((pane.right() - line) - list.right(), scaledSize(12));
        QCOMPARE((pane.bottom() - line) - list.bottom(), scaledSize(12));
    }
    m_appearance->setScale(100);
}

void TestMainWindow::a_chosen_row_under_a_device_is_blue_across_the_whole_row()
{
    Device server = device(QStringLiteral("192.0.2.15"), DeviceStatus::Alive, QStringLiteral("homeassistant"));
    server.shares = {{.name = QStringLiteral("config"), .isPrinter = false, .remark = {}},
                     {.name = QStringLiteral("local_apps"), .isPrinter = false, .remark = {}}};
    m_window->results().putDevice(server);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    DeviceView* view = m_window->currentView();
    const QModelIndex device = view->model()->index(0, 0);
    view->expand(device);
    const QModelIndex share = view->model()->index(1, 0, device);
    view->selectionModel()->select(share, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    QApplication::processEvents();
    const QRect row = view->visualRect(share);
    const QImage picture = view->viewport()->grab().toImage();
    const QColor blue = view->palette().color(QPalette::Active, QPalette::Highlight);
    // Left of the Name column, where the Status column and the arrow's indent are, and under the text: the same blue.
    const int y = row.center().y();
    for (const int x : {2, view->header()->sectionViewportPosition(DeviceListModel::Name) - 3, row.right() - 3}) {
        QVERIFY2(picture.pixelColor(x, y) == blue,
                 qPrintable(QStringLiteral("x %1: %2").arg(x).arg(picture.pixelColor(x, y).name())));
    }
    m_window->hide();
}

void TestMainWindow::the_list_shows_no_tooltips()
{
    // No cell of the list has a tooltip: not a device row, a service row or a shared folder (the owner).
    Device server = device(QStringLiteral("192.0.2.16"), DeviceStatus::Alive, QStringLiteral("backup"));
    server.mac = QStringLiteral("7C:10:C9:45:EF:07");
    server.services = {{.kind = DeviceService::Kind::Http, .port = 80, .banner = QStringLiteral("Apache/2")}};
    server.shares = {{.name = QStringLiteral("Pictures"), .isPrinter = false, .remark = QStringLiteral("Holidays")}};
    m_window->results().putDevice(server);
    QAbstractItemModel* shown = m_window->currentView()->model();
    const QModelIndex row = shown->index(0, 0);
    for (int column = 0; column < shown->columnCount(); ++column) {
        QVERIFY(!shown->index(0, column).data(Qt::ToolTipRole).isValid());
    }
    QVERIFY(!shown->index(0, 0, row).data(Qt::ToolTipRole).isValid());
    QVERIFY(!shown->index(1, 0, row).data(Qt::ToolTipRole).isValid());
}

QTEST_MAIN(TestMainWindow)
#include "test_main_window.moc"
