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

#pragma once

#include "device_filter_model.h"
#include "device.h"
#include "scanner.h"

#include <QMainWindow>

// --- Version ------------------------------------------------------------
// main_window.h 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: The About box is the shared CAboutBox (changelist DM)
// v1.5.131: keepPlaces (changelist CO)
// v1.3.113: Comment: alternate rows are in Settings > General (changelist BX)
// v1.3.111: showRangePlaceholder: the range box's text on the Favorites tab, also after a change of language
// v1.2.108: The Copy items and Help > Keyboard shortcuts... as actions; every action's keys from the settings
// v1.2.97: The View ticks Show alive, Only listening, Only recognized, Only unrecognized, Only silent
// v1.2.96: The View ticks Show listening, recognized, unrecognized, silent, dead and unknown
// v1.2.92: placeLists
// v1.2.91: View > Fit columns
// v1.2.90: Show unrecognized; the Details pane on a handle, with (i), Print and Save on the tab bar
// v1.2.89: scanAddresses can empty the list first
// v1.0.41: The label Profile:
// v1.0.38: The Profile dropdown
// v0.0.29: The update: the automatic check, the offer, the close for Restart
// v0.0.24: The drop of results on the Favorites tab
// v0.0.12: Help > About... and F1 open the About box
// v0.0.11: Save as, Scan from file, favorites kept and loaded, Print preview, Print
// v0.0.9: The device commands, the right-click menus and the Details pane
// v0.0.8: Follows Settings > Misc
// v0.0.6: Scan, Stop, Pause and the progress
// v0.0.5: The menus, toolbars, range box, Search, tabs, device lists and status bar
// v0.0.3: Settings > Options... opens the Settings window
// v0.0.2: Initial release: the title, the size and place kept between starts

class QLabel;
class QComboBox;
class QLineEdit;
class QProgressBar;
class QSettings;
class QHBoxLayout;
class QTabWidget;
class QToolButton;
class QToolBar;

class CAboutBox; // the shared About window, outside the namespace

namespace chrono_ip_scanner {

class Appearance;
class DeviceListModel;
class DetailsPane;
class InfoPane;
class DeviceView;
class RangeBox;
class SettingsWindow;
class UpdateAvailableDialog;
class Updater;

// Every command of the menus and toolbars (REQUIREMENTS.md, B3, B4).
struct MainActions
{
    QAction* scanFromFile = nullptr;
    QAction* loadFavorites = nullptr;
    QAction* saveAs = nullptr;
    QAction* printPreview = nullptr;
    QAction* print = nullptr;
    QAction* exit = nullptr;
    QAction* expandAll = nullptr;
    QAction* collapseAll = nullptr;
    QAction* showAlive = nullptr;
    QAction* onlyListening = nullptr;
    QAction* onlyRecognized = nullptr;
    QAction* onlyUnrecognized = nullptr;
    QAction* onlySilent = nullptr;
    QAction* showDead = nullptr;
    QAction* showUnknown = nullptr;
    QAction* showMiscToolbar = nullptr;
    QAction* showActionToolbar = nullptr;
    QAction* lockToolbars = nullptr;
    QAction* fitColumns = nullptr;
    QAction* showDetails = nullptr;
    QAction* options = nullptr;
    QAction* supportPage = nullptr;
    QAction* about = nullptr;
    QAction* scan = nullptr;
    QAction* pause = nullptr;
    QAction* subnetThis = nullptr;
    QAction* subnetClassC = nullptr;
    QAction* explore = nullptr;
    QAction* http = nullptr;
    QAction* https = nullptr;
    QAction* ftp = nullptr;
    QAction* rdp = nullptr;
    QAction* wakeOnLan = nullptr;
    // Of the right-click menu (B7).
    QAction* ping = nullptr;
    QAction* tracert = nullptr;
    QAction* telnet = nullptr;
    QAction* ssh = nullptr;
    QAction* rescan = nullptr;
    QAction* saveSelected = nullptr;
    QAction* addToFavorites = nullptr;
    QAction* deleteFavorite = nullptr;
    QAction* rename = nullptr;
    QAction* editComment = nullptr;
    QAction* shutDown = nullptr;
    QAction* abortShutDown = nullptr;
    // The right-click menu's Copy items, actions so they can have keys (B10.7).
    QAction* copyAll = nullptr;
    QAction* copyShares = nullptr;
    QAction* copyName = nullptr;
    QAction* copyIp = nullptr;
    QAction* copyGroup = nullptr;
    QAction* copyManufacturer = nullptr;
    QAction* copyMac = nullptr;
    // Help > Keyboard shortcuts...: Settings at its Keyboard shortcuts section.
    QAction* keyboardShortcuts = nullptr;
};

// The main window (REQUIREMENTS.md, B2): menus, toolbars, the range box and Search, the Results and Favorites tabs
// and the status bar, each part at the reference program's place.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QSettings& settings, Appearance& appearance, QWidget* parent = nullptr);
    ~MainWindow() override;

    // Settings > Options...: one Settings window, brought to the front when it is already open.
    SettingsWindow* showSettings();
    // Help > About... and F1: one About box, brought to the front when it is already open (B12).
    CAboutBox* showAbout();

    // The update (REQUIREMENTS.md, Part A section 11) and its dialog box, once an update was found.
    Updater& updater() const { return *m_updater; }
    UpdateAvailableDialog* updateDialog() const { return m_updateDialog; }

    // A later start asked for this window: it comes to the front, also from the taskbar.
    void comeToFront(const QByteArray& activationToken);

    const MainActions& actions() const { return m_actions; }
    RangeBox* rangeBox() const { return m_rangeBox; }
    QLineEdit* searchBox() const { return m_search; }
    QTabWidget* tabs() const { return m_tabs; }
    QComboBox* profileBox() const { return m_profile; }
    QToolBar* miscToolbar() const { return m_miscToolbar; }
    QToolBar* actionToolbar() const { return m_actionToolbar; }
    DeviceListModel& results() const { return *m_resultsModel; }
    DeviceListModel& favorites() const { return *m_favoritesModel; }
    DeviceView* currentView() const;
    bool isFavoritesShown() const;
    QString statusText() const;
    bool isScanning() const;
    // Scan: the ranges in the range box, or the favorites on the Favorites tab (B4, B5.4).
    void startScan();
    void stopScan();
    // The devices chosen in the list in front, each once.
    QList<Device> selectedDevices() const;
    DetailsPane* detailsPane() const;
    // The frame line round the tab pages, in the tab widget; for the tests too.
    QRect tabPane() const;
    void addToFavorites(const QList<Device>& devices);
    // The right-click menu of a row of the list in front (B7).
    QMenu* menuFor(const QModelIndex& index);
    // Writes these devices to a file as its ending says: .html, .xml or .csv (B8.1).
    bool saveDevices(const QList<Device>& devices, const QString& path, bool comma);
    // Reads the favorites of an XML file into the Favorites tab; false when it holds none (B8.3).
    bool loadFavorites(const QString& path);
    // The text of a ranges file into the range box (B8.2).
    bool readRanges(const QString& path);
    // The list in front as it prints: a table with the shown columns.
    QString printedList() const;

    // The action of a name of keyboard_shortcuts.h, or nullptr.
    QAction* actionNamed(const QString& id) const;

protected:
    void closeEvent(QCloseEvent* event) override;
    // The window's place and size, its panes and its columns, as they are now.
    void keepPlaces();
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    bool acceptsResultsDrop(QEvent* event);
    void makeActions();
    void makeMenus();
    void makeToolbars();
    void makeCentre();
    void placeParts();
    // The list 12 pixels inside its tab page's frame on every side.
    void placeLists();
    void showTab();
    // On the Favorites tab the range box says the favorites are scanned (B5.4).
    void showRangePlaceholder();
    void showStatus();
    void showListActions();
    void setShown(DeviceFilterModel::Kind kind, bool shown);
    DeviceListModel& currentModel() const;
    void makeScan();
    void showProbed(const ProbeResult& result);
    void showProgress(int done, int total);
    void showScanEnded();
    void showScanning(bool scanning);
    // What Settings > General changes in the window: alternate rows; the favorites after Delete stored data.
    void applySettings();
    // Every action gets the keys of Settings > Keyboard shortcuts; its menu shows the first (B10.7).
    void applyKeys();
    void makeDeviceActions();
    void showContextMenu(const QPoint& at);
    void showSelection();
    // Print and Save on the tab bar: shown while the Details pane is open, usable while it shows a device.
    void showDetailsButtons();
    void keepEdited(const Device& device);
    // The name and comment the person gave this device before, put back after a scan (B7.6).
    void putKept(Device& device) const;
    // Scans the addresses into the model; emptyFirst empties it once the scan really starts (B4).
    void scanAddresses(const QList<quint32>& addresses, DeviceListModel* model, bool emptyFirst = false);
    // The profiles in the Profile dropdown, the chosen one shown (B5.7).
    void fillProfiles();
    void copy(const QString& what);
    void runOnSelected(int tool);
    void makeFileActions();
    void askSave(const QList<Device>& devices);
    void keepFavorites();
    void readKeptFavorites();
    QStringList shownColumns() const;
    void makeUpdates();
    // A found update: asked for by hand it comes forward at once; found by itself it waits until it can be shown.
    void offerUpdate(bool byHand);
    void offerWaitingUpdate();

    QSettings& m_settings;
    Appearance& m_appearance;
    SettingsWindow* m_settingsWindow = nullptr;
    CAboutBox* m_about = nullptr;
    Updater* m_updater = nullptr;
    UpdateAvailableDialog* m_updateDialog = nullptr;
    bool m_updateWaiting = false;
    MainActions m_actions;
    QToolBar* m_miscToolbar = nullptr;
    QToolBar* m_actionToolbar = nullptr;
    QWidget* m_centre = nullptr;
    RangeBox* m_rangeBox = nullptr;
    QLineEdit* m_search = nullptr;
    QLabel* m_profileLabel = nullptr;
    QComboBox* m_profile = nullptr;
    QTabWidget* m_tabs = nullptr;
    DeviceListModel* m_resultsModel = nullptr;
    DeviceFilterModel* m_resultsFilter = nullptr;
    DeviceView* m_resultsView = nullptr;
    DeviceListModel* m_favoritesModel = nullptr;
    DeviceFilterModel* m_favoritesFilter = nullptr;
    DeviceView* m_favoritesView = nullptr;
    DetailsPane* m_resultsDetails = nullptr;
    DetailsPane* m_favoritesDetails = nullptr;
    InfoPane* m_resultsPane = nullptr;
    QList<QHBoxLayout*> m_pageLayouts; // the Results and Favorites pages
    InfoPane* m_favoritesPane = nullptr;
    QToolButton* m_detailsButton = nullptr; // (i) on the tab bar
    QToolButton* m_detailsPrint = nullptr;
    QToolButton* m_detailsSave = nullptr;
    QLabel* m_statusText = nullptr;
    QProgressBar* m_progress = nullptr;
    Scanner* m_scanner = nullptr;
    DeviceListModel* m_scanned = nullptr; // the list the running scan fills
    int m_percent = -1;                   // shown before the counts while a scan runs
};

} // namespace chrono_ip_scanner
