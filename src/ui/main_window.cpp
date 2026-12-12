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

#include "main_window.h"

#include "details_pane.h"
#include "device_filter_model.h"
#include "device_list_model.h"
#include "device_view.h"
#include "fixed_places.h"
#include "program_restart.h"
#include "language_switch.h"
#include "range_box.h"
#include "scan_profiles.h"
#include "settings/info_pane.h"
#include "settings/program_scale.h"
#include "settings/round_button.h"
#include "settings/section_general.h"
#include "settings/section_scanning.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "toolbar_icon.h"
#include "version.h"

#include <QCloseEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOptionTabWidgetFrame>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QToolBar>

// --- Version ------------------------------------------------------------
// main_window.cpp 1.5.140

// --- Version history ----------------------------------------------------
// v1.5.140: The kept size without the Details pane (changelist CX)
// v1.5.131: keepPlaces; the factory reset restarts through the one restart function (changelist CO)
// v1.3.113: Delete stored data is in Settings > General (changelist BX)
// v1.3.111: Its texts follow a change of language; the scan results stay (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.108: The keys of Settings > Keyboard shortcuts are applied with the other settings
// v1.2.102: The View ticks filter only the Results list; the Favorites list shows every favorite
// v1.2.97: The View ticks Show alive, Only listening, Only recognized, Only unrecognized, Only silent
// v1.2.96: The Profile dropdown shows up to 16 rows; the View ticks Show listening, recognized, unrecognized,
//          silent, dead and unknown
// v1.2.92: 12 pixels from the tab page's frame to the list on every side
// v1.2.91: View > Fit columns
// v1.2.90: Show unrecognized; the Details pane on a handle, opened by (i) on the tab bar with Print and Save
// v1.2.87: Apply in Settings puts the settings in use, as OK does
// v1.2.73: No Fingerprints section to load after Delete stored data (D-016)
// v1.1.69: Delete stored data brings back the program's files at once
// v1.0.47: Delete stored data shows the predefined services in Profiles, Services
// v1.0.41: The label Profile: in front of the Profile dropdown, as the owner drew it
// v1.0.38: The Profile dropdown between the range box and Search
// v1.0.36: User and Date follow the chosen profile
// v1.0.35: Delete stored data empties the open Services section
// v1.0.32: Delete stored data also empties the open Custom services section
// v0.0.29: The update made with the window
// v0.0.27: The range box has the keyboard focus at the start (the owner)
// v0.0.24: The selected results dragged onto the Favorites tab are added to the favorites
// v0.0.21: The owner's first-start size
// v0.0.18: The version number in the window title
// v0.0.9: A Details pane beside each list
// v0.0.8: Follows Settings > Misc
// v0.0.6: The scan, and its percentage in the status bar
// v0.0.5: The range box, Search, the Results and Favorites tabs and the status bar, at the reference's places
// v0.0.3: Settings > Options... opens the Settings window
// v0.0.2: Initial release: the title, the size and place kept between starts

namespace chrono_ip_scanner {

namespace {

const QString geometryKey = QStringLiteral("window/geometry");
// How much wider the kept size was because of the Details pane: the size is used without it (the owner, Q267).
const QString detailsExtraKey = QStringLiteral("window/details-extra");
const QString stateKey = QStringLiteral("window/toolbars");
// The client area at the first start: the owner's own, in the program's pixels at 100% (his screenshot of 0.0.20).
constexpr int firstWidth = 1092;
constexpr int firstHeight = 697;
// Its parts below the toolbar, in its pixels from the toolbar's bottom edge.
constexpr int edge = 3;          // the range box's and the Search box's distance to the window's sides
constexpr int boxTop = 3;
constexpr int boxHeight = 26;
constexpr int searchWidth = 183;
// The label Profile: and the Profile dropdown between them, as the owner drew them (his drawing of 1.0.40).
constexpr int profileWidth = 124;
constexpr int profileRows = 16;     // rows the Profile dropdown shows before it scrolls
constexpr int profileLabelGap = 26; // between the range box and the label
constexpr int labelGap = 7;         // between the label and the dropdown
constexpr int profileGap = 24;      // between the dropdown and the Search box
const QString editProfiles = QStringLiteral("#edit");
constexpr int tabsLeft = 2;
constexpr int tabsTop = 32;
// From the tab page's frame line to the list's frame line on every side, in the program's pixels (the owner,
// 3 December 2026).
constexpr int listGap = 12;

} // namespace

MainWindow::MainWindow(QSettings& settings, Appearance& appearance, QWidget* parent)
    : QMainWindow(parent)
    , m_settings(settings)
    , m_appearance(appearance)
{
    // The name and the version the program really is, from the project() line (L-1).
    setWindowTitle(QStringLiteral("Chrono IP Scanner %1").arg(programVersion()));
    makeActions();
    makeMenus();
    makeToolbars();
    makeCentre();
    using Kind = DeviceFilterModel::Kind;
    m_favoritesFilter->setShown(Kind::Unknown, true);
    setShown(Kind::Alive, m_actions.showAlive->isChecked());
    setShown(Kind::Listening, m_actions.onlyListening->isChecked());
    setShown(Kind::Recognized, m_actions.onlyRecognized->isChecked());
    setShown(Kind::Unrecognized, m_actions.onlyUnrecognized->isChecked());
    setShown(Kind::Silent, m_actions.onlySilent->isChecked());
    setShown(Kind::Dead, m_actions.showDead->isChecked());
    setShown(Kind::Unknown, m_actions.showUnknown->isChecked());
    // View > Fit columns, in both lists (B3).
    const auto fit = [this](bool on) {
        m_resultsView->setFitColumns(on);
        m_favoritesView->setFitColumns(on);
        m_settings.setValue(QStringLiteral("view/fit-columns"), on);
    };
    fit(m_actions.fitColumns->isChecked());
    connect(m_actions.fitColumns, &QAction::toggled, this, fit);
    m_statusText = new QLabel;
    m_progress = new QProgressBar;
    m_progress->setTextVisible(false);
    m_progress->hide();
    statusBar()->addWidget(m_statusText);
    statusBar()->addWidget(m_progress, 1);
    statusBar()->setSizeGripEnabled(true);

    resize(scaledSize(firstWidth), scaledSize(firstHeight));
    // The size and place it had when it closed (REQUIREMENTS.md, Part A section 3); a damaged value is ignored.
    const QByteArray kept = m_settings.value(geometryKey).toByteArray();
    if (!kept.isEmpty() && restoreGeometry(kept) && !isMaximized()) {
        resize(width() - std::clamp(m_settings.value(detailsExtraKey, 0).toInt(), 0, width() / 2), height());
    }
    restoreState(m_settings.value(stateKey).toByteArray());
    makeScan();
    makeDeviceActions();
    makeFileActions();
    makeUpdates();
    applySettings();
    // The menu ticks follow the toolbars as they really are.
    m_actions.showMiscToolbar->setChecked(m_miscToolbar->isVisibleTo(this) || !m_miscToolbar->isHidden());
    m_actions.showActionToolbar->setChecked(!m_actionToolbar->isHidden());
    showTab();
    // Every text in the language in use, also after it changes in Settings > General (Part A section 5.1); the
    // devices, the scan and what is chosen stay as they are.
    showTranslated(this, [this] {
        m_rangeBox->setExample(tr("Example: %1").arg(QStringLiteral("192.0.2.1-100, 192.0.2.200")));
        m_profileLabel->setText(tr("Profile:"));
        m_profile->setToolTip(tr("What every device is asked: the profile, set in Settings > Profiles"));
        m_search->setPlaceholderText(tr("Search"));
        m_detailsPrint->setToolTip(tr("Print"));
        m_detailsSave->setToolTip(tr("Save"));
        m_detailsButton->setToolTip(tr("Details"));
        m_tabs->setTabText(0, tr("Results"));
        m_tabs->setTabText(1, tr("Favorites"));
        fillProfiles();
        showRangePlaceholder();
        showStatus();
        placeParts();
    });
}

MainWindow::~MainWindow() = default;

void MainWindow::makeCentre()
{
    m_centre = new QWidget;
    setCentralWidget(m_centre);
    m_rangeBox = new RangeBox(m_centre);
    m_profile = new QComboBox(m_centre);
    m_profileLabel = new QLabel(m_centre);
    m_profileLabel->setBuddy(m_profile);
    // Every profile and "Edit profiles..." without scrolling, up to 16 rows (the owner, 4 December 2026).
    m_profile->setMaxVisibleItems(profileRows);
    m_search = new QLineEdit(m_centre);
    m_search->addAction(toolbarIcon(QStringLiteral("search")), QLineEdit::TrailingPosition);
    m_tabs = new QTabWidget(m_centre);

    m_resultsModel = new DeviceListModel(this);
    m_resultsFilter = new DeviceFilterModel(this);
    m_resultsFilter->setSourceModel(m_resultsModel);
    m_favoritesModel = new DeviceListModel(this);
    m_favoritesFilter = new DeviceFilterModel(this);
    m_favoritesFilter->setSourceModel(m_favoritesModel);
    m_resultsView = new DeviceView(*m_resultsModel, *m_resultsFilter, m_settings, QStringLiteral("results"));
    m_favoritesView = new DeviceView(*m_favoritesModel, *m_favoritesFilter, m_settings, QStringLiteral("favorites"));
    // The selected results can be dragged onto the Favorites tab, as in the reference program (B7.5).
    m_resultsView->setDragEnabled(true);
    m_resultsView->setDragDropMode(QAbstractItemView::DragOnly);
    m_resultsView->setDefaultDropAction(Qt::CopyAction);
    m_resultsDetails = new DetailsPane(m_settings);
    m_favoritesDetails = new DetailsPane(m_settings);
    // At the far right of the tab bar: Print and Save of the Details pane while it is open, then the (i) that opens
    // and closes it on both tabs (the owner, 3 December 2026).
    m_detailsPrint = new QToolButton;
    m_detailsPrint->setIcon(toolbarIcon(QStringLiteral("print")));
    m_detailsSave = new QToolButton;
    m_detailsSave->setIcon(toolbarIcon(QStringLiteral("save")));
    m_detailsButton = new RoundButton;
    m_detailsButton->setObjectName(QStringLiteral("details"));
    m_detailsButton->setIcon(toolbarIcon(QStringLiteral("about")));
    auto* corner = new QWidget;
    auto* cornerRow = new QHBoxLayout(corner);
    cornerRow->setContentsMargins(0, 0, 0, 0);
    for (QToolButton* button : {m_detailsPrint, m_detailsSave, m_detailsButton}) {
        button->setAutoRaise(true);
        cornerRow->addWidget(button);
    }
    whenScaled(corner, [this, cornerRow] {
        cornerRow->setSpacing(scaledSize(2));
        for (QToolButton* button : {m_detailsPrint, m_detailsSave, m_detailsButton}) {
            button->setIconSize(QSize(scaledSize(16), scaledSize(16)));
        }
    });
    m_tabs->setCornerWidget(corner, Qt::TopRightCorner);
    const std::pair<DeviceView*, DetailsPane*> pages[] = {{m_resultsView, m_resultsDetails},
                                                          {m_favoritesView, m_favoritesDetails}};
    for (const auto& [view, details] : pages) {
        const bool isFavoritesPage = view == m_favoritesView;
        auto* page = new QWidget;
        auto* layout = new QHBoxLayout(page);
        // The Details pane right of the list on a handle, as in Settings > Profiles, Services; closed, a strip in the
        // margin right of the list opens it (B3). First about a third of the width (capture 42).
        auto* pane = new InfoPane(page, view, details, m_detailsButton, m_settings,
                                  {QStringLiteral("view/show-details"), QStringLiteral("view/details-width")},
                                  [] { return placedSize(352); });
        (isFavoritesPage ? m_favoritesPane : m_resultsPane) = pane;
        layout->addWidget(pane->splitter(), 1);
        m_pageLayouts.append(layout);
        // Where the tab widget puts its page decides the margins round the list.
        page->installEventFilter(this);
        m_tabs->addTab(page, QString());
    }
    for (DeviceListModel* model : {m_resultsModel, m_favoritesModel}) {
        connect(model, &QAbstractItemModel::rowsInserted, this, [this] { showStatus(); showListActions(); });
        connect(model, &QAbstractItemModel::rowsRemoved, this, [this] { showStatus(); showListActions(); });
        connect(model, &QAbstractItemModel::modelReset, this, [this] { showStatus(); showListActions(); });
        connect(model, &QAbstractItemModel::dataChanged, this, [this] { showStatus(); });
    }
    connect(m_tabs, &QTabWidget::currentChanged, this, &MainWindow::showTab);
    fillProfiles();
    connect(m_profile, &QComboBox::activated, this, [this](int index) {
        const QString key = m_profile->itemData(index).toString();
        if (key == editProfiles) {
            // Back to the profile chosen, and to the place where profiles are made.
            fillProfiles();
            showSettings()->showSection(settings_sections::profiles);
            return;
        }
        setChosenProfileKey(m_settings, key);
        applySettings();
    });
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text) {
        m_resultsFilter->setSearchText(text);
        m_favoritesFilter->setSearchText(text);
    });
    m_centre->installEventFilter(this);
    m_tabs->tabBar()->setAcceptDrops(true);
    m_tabs->tabBar()->installEventFilter(this);
    // At the start the range box has the keyboard focus, so the range can be typed at once (the owner).
    m_rangeBox->setFocus();
    whenScaled(this, [this] {
        placeParts();
        placeLists();
    });
}

QRect MainWindow::tabPane() const
{
    // The frame the style draws round the tab pages, asked as the tab widget asks it: with the tab bar and the
    // corner buttons.
    QStyleOptionTabWidgetFrame option;
    option.initFrom(m_tabs);
    option.shape = m_tabs->tabBar()->shape();
    option.lineWidth = m_tabs->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, m_tabs);
    option.tabBarSize = m_tabs->tabBar()->sizeHint();
    option.tabBarRect = m_tabs->tabBar()->geometry();
    option.selectedTabRect = m_tabs->tabBar()->tabRect(m_tabs->currentIndex()).translated(option.tabBarRect.topLeft());
    if (QWidget* corner = m_tabs->cornerWidget(Qt::TopRightCorner); corner != nullptr && corner->isVisible()) {
        option.rightCornerWidgetSize = corner->sizeHint();
    }
    return m_tabs->style()->subElementRect(QStyle::SE_TabWidgetTabPane, &option, m_tabs);
}

void MainWindow::placeLists()
{
    // 12 pixels from the tab page's frame line to the list's, on every side: what the style puts between its frame
    // and the page is taken off (the owner, 3 December 2026).
    const QRect pane = tabPane();
    const int line = m_tabs->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, m_tabs);
    QWidget* shown = m_tabs->currentWidget();
    if (shown == nullptr) {
        return;
    }
    const QRect page(shown->mapTo(m_tabs, QPoint(0, 0)), shown->size());
    const int gap = scaledSize(listGap);
    const QMargins margins(std::max(gap - (page.left() - pane.left() - line), 0),
                           std::max(gap - (page.top() - pane.top() - line), 0),
                           std::max(gap - (pane.right() - line - page.right()), 0),
                           std::max(gap - (pane.bottom() - line - page.bottom()), 0));
    for (QHBoxLayout* layout : m_pageLayouts) {
        layout->setContentsMargins(margins);
    }
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_centre && (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest)) {
        placeParts();
        placeLists();
    }
    if (m_tabs != nullptr && watched == m_tabs->currentWidget()
        && (event->type() == QEvent::Resize || event->type() == QEvent::Move)) {
        placeLists();
    }
    if (watched == m_tabs->tabBar()) {
        return acceptsResultsDrop(event);
    }
    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::acceptsResultsDrop(QEvent* event)
{
    // Results dragged onto the Favorites tab itself: they are copied there, as Add to favorites does (B7.5); the
    // Results tab stays shown. Anywhere else on the tabs the pointer shows they cannot be dropped.
    const auto type = event->type();
    if (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop) {
        return false;
    }
    auto* drop = static_cast<QDropEvent*>(event);
    const bool fromResults = drop->source() == m_resultsView;
    const bool onFavorites = m_tabs->tabBar()->tabAt(drop->position().toPoint()) == 1;
    if (type == QEvent::DragEnter) {
        // Accepted for the whole tab bar, so DragMove follows and can say yes or no per place.
        fromResults ? drop->acceptProposedAction() : drop->ignore();
        return true;
    }
    if (!fromResults || !onFavorites) {
        drop->ignore();
        return true;
    }
    drop->setDropAction(Qt::CopyAction);
    drop->accept();
    if (type == QEvent::Drop) {
        addToFavorites(selectedDevices());
    }
    return true;
}

void MainWindow::fillProfiles()
{
    const QSignalBlocker quiet(m_profile);
    m_profile->clear();
    for (const ScanProfile& profile : sortedProfiles(readScanSetup(m_settings).profiles)) {
        m_profile->addItem(profile.name, profile.key);
    }
    m_profile->insertSeparator(m_profile->count());
    m_profile->addItem(tr("Edit profiles..."), editProfiles);
    const int chosen = m_profile->findData(chosenProfileKey(m_settings));
    m_profile->setCurrentIndex(chosen >= 0 ? chosen : m_profile->findData(defaultProfileKey));
}

void MainWindow::placeParts()
{
    // Every part where the reference program has it; the range box and the tabs grow with the window, the Search
    // box keeps its width at the right.
    const int width = m_centre->width();
    const int height = m_centre->height();
    const int searchX = width - placedSize(edge) - placedSize(searchWidth);
    const int top = placedSize(boxTop);
    const int boxes = placedSize(boxHeight);
    const int profileX = searchX - placedSize(profileGap) - placedSize(profileWidth);
    const int labelWidth = m_profileLabel->sizeHint().width();
    const int labelX = profileX - placedSize(labelGap) - labelWidth;
    m_rangeBox->setGeometry(placedSize(edge), top, std::max(0, labelX - placedSize(profileLabelGap) - placedSize(edge)),
                            boxes);
    m_profileLabel->setGeometry(labelX, top, labelWidth, boxes);
    m_profile->setGeometry(profileX, top, placedSize(profileWidth), boxes);
    m_search->setGeometry(searchX, top, placedSize(searchWidth), boxes);
    const int tabsY = placedSize(tabsTop);
    m_tabs->setGeometry(placedSize(tabsLeft), tabsY, std::max(0, width - 2 * placedSize(tabsLeft)),
                        std::max(0, height - tabsY));
}

DeviceListModel& MainWindow::currentModel() const
{
    return isFavoritesShown() ? *m_favoritesModel : *m_resultsModel;
}

DeviceView* MainWindow::currentView() const
{
    return isFavoritesShown() ? m_favoritesView : m_resultsView;
}

bool MainWindow::isFavoritesShown() const
{
    return m_tabs->currentIndex() == 1;
}

void MainWindow::showTab()
{
    // On the Favorites tab Scan scans the favorites: the range box is greyed and says so (B5.4).
    const bool favorites = isFavoritesShown();
    m_rangeBox->setEnabled(!favorites);
    showRangePlaceholder();
    if (favorites) {
        m_rangeBox->setProperty("typed", m_rangeBox->text());
        m_rangeBox->clear();
    } else if (m_rangeBox->text().isEmpty()) {
        m_rangeBox->setText(m_rangeBox->property("typed").toString());
    }
    showStatus();
    showListActions();
    // The pane at the width last given to it, on either tab.
    if (InfoPane* pane = favorites ? m_favoritesPane : m_resultsPane) {
        pane->showKeptWidth();
    }
    if (m_resultsDetails != nullptr && m_detailsPrint != nullptr) {
        showDetailsButtons();
    }
}

void MainWindow::showRangePlaceholder()
{
    m_rangeBox->setPlaceholderText(isFavoritesShown() ? tr("Favorites list will be scanned") : QString());
}

QString MainWindow::statusText() const
{
    const DeviceListModel& model = m_scanned != nullptr ? *m_scanned : currentModel();
    // While a scan runs the percentage comes first (B9.2).
    const int alive = model.count(DeviceStatus::Alive);
    const int dead = model.count(DeviceStatus::Dead);
    const int unknown = model.count(DeviceStatus::Unknown);
    if (m_percent >= 0) {
        //: %1 is the percentage of the scan done; %2, %3 and %4 are numbers of devices
        return tr("%1%, %2 alive, %3 dead, %4 unknown").arg(m_percent).arg(alive).arg(dead).arg(unknown);
    }
    //: %1, %2 and %3 are numbers of devices
    return tr("%1 alive, %2 dead, %3 unknown").arg(alive).arg(dead).arg(unknown);
}

void MainWindow::showStatus()
{
    m_statusText->setText(statusText());
}

void MainWindow::showListActions()
{
    // Greyed while the list is empty (B3.2).
    const bool any = !currentModel().devices().isEmpty();
    for (QAction* action : {m_actions.saveAs, m_actions.printPreview, m_actions.print, m_actions.expandAll,
                            m_actions.collapseAll}) {
        action->setEnabled(any);
    }
}

void MainWindow::applySettings()
{
    applyKeys();
    const bool alternate = m_settings.value(scan_settings::alternateRows, false).toBool();
    m_resultsView->setAlternatingRowColors(alternate);
    m_favoritesView->setAlternatingRowColors(alternate);
    // User and Date can be shown only while they are scanned (B6.2).
    fillProfiles();
    const ScanProfile profile = chosenProfile(m_settings);
    const bool userOrDate = profile.user || profile.date;
    m_resultsView->setUserAndDateAvailable(userOrDate);
    m_favoritesView->setUserAndDateAvailable(userOrDate);
}

void MainWindow::setShown(DeviceFilterModel::Kind kind, bool shown)
{
    // Only the Results list: the Favorites list always shows every favorite, whose status is from its last scan (the
    // owner, 4 December 2026).
    m_resultsFilter->setShown(kind, shown);
}

SettingsWindow* MainWindow::showSettings()
{
    if (m_settingsWindow == nullptr) {
        m_settingsWindow =
            new SettingsWindow({.settings = m_settings, .appearance = m_appearance, .updater = m_updater}, this);
        m_settingsWindow->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_settingsWindow, &QObject::destroyed, this, [this] { m_settingsWindow = nullptr; });
        connect(m_settingsWindow, &QDialog::finished, this, &MainWindow::applySettings);
        connect(m_settingsWindow, &SettingsWindow::applied, this, &MainWindow::applySettings);
        if (auto* general = qobject_cast<GeneralSection*>(m_settingsWindow->section(settings_sections::general))) {
            // The factory reset (application-requirements.md, section 12): a running scan stops, then the program
            // ends at once, its settings files are deleted and it starts again.
            connect(general, &GeneralSection::factoryResetRequested, this, [this] {
                stopScan();
                requestRestart(true);
            });
        }
        m_settingsWindow->open();
    }
    m_settingsWindow->raise();
    m_settingsWindow->activateWindow();
    return m_settingsWindow;
}

void MainWindow::comeToFront(const QByteArray& activationToken)
{
    if (!activationToken.isEmpty()) {
        // Where Qt takes it from when a window is activated: on Wayland it lets this window come to the front.
        qputenv("XDG_ACTIVATION_TOKEN", activationToken);
    }
    if (isMinimized()) {
        showNormal();
    }
    show();
    raise();
    activateWindow();
}

void MainWindow::keepPlaces()
{
    m_settings.setValue(geometryKey, saveGeometry());
    m_settings.setValue(detailsExtraKey, InfoPane::extraWidth(this));
    m_settings.setValue(stateKey, saveState());
    m_resultsView->keepColumns();
    m_favoritesView->keepColumns();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    keepPlaces();
    QMainWindow::closeEvent(event);
}

} // namespace chrono_ip_scanner
