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

#include "app_setup.h"
#include "c_about_box.h"
#include "device_view.h"
#include "device_filter_model.h"
#include "fixed_places.h"
#include "indented_menu_style.h"
#include "keyboard_shortcuts.h"
#include "language_switch.h"
#include "license_file.h"
#include "release_check.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "settings/theme.h"
#include "toolbar_icon.h"
#include "updater.h"
#include "version.h"
#include "window_place.h"

#include <QDesktopServices>
#include <QFontMetricsF>
#include <QHash>
#include <QMenuBar>
#include <QSettings>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QtMath>

#include <algorithm>
#include <tuple>

// --- Version ------------------------------------------------------------
// main_window_menus.cpp 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: Help > About... and F1 open the shared CAboutBox (changelist DM)
// v1.3.111: The menus, the actions and the toolbars follow a change of language (changelist BW)
// v1.3.110: The Scan button widens for a language whose Scan or Stop is wider than "Scan" (changelist BV)
// v1.2.108: Every action takes its keys from Settings > Keyboard shortcuts; Help > Keyboard shortcuts... (changelist BS)
// v1.2.103: Only recognized and Only unrecognized two steps in, under Only listening, and linked to it
// v1.2.101: Shortcuts for Show alive, the Only ticks, Show dead and Show unknown
// v1.2.100: The Only ticks side by side one step in under Show alive, no link between them
// v1.2.98: The View menu keeps the program's style; its Only ticks are indented by that style; never greyed:
//          ticking an item ticks the items above it, unticking one unticks the items below it
// v1.2.97: View > Show alive back on top, with Only listening (Only recognized, Only unrecognized) and Only silent
//          one and two steps in, narrowing it
// v1.2.96: View > Show listening (Show recognized, Show unrecognized one step in), Show silent; Expand all and
//          Collapse all set the list's sticky Expand/Collapse toggle
// v1.2.91: View > Fit columns
// v1.2.90: View > Show unrecognized
// v0.0.29: The About box checks for an update through the window's updater
// v0.0.26: Every toolbar button but Scan square (the owner)
// v0.0.20: The Scan button 26 pixels narrower (the owner)
// v0.0.19: The toolbar buttons 24 pixels lower (the owner's mockup)
// v0.0.17: Every toolbar button has a permanent button frame
// v0.0.12: About... opens the About box
// v0.0.5: Initial release: the menus and the toolbars of the reference program

namespace chrono_ip_scanner {

namespace {

const QString supportPage = QStringLiteral("https://github.com/rob-vandenberg/chrono-ip-scanner");
// The size of a toolbar button, in the reference program's pixels (measured). The height is the owner's own: 24
// pixels lower than the reference's 47 at desktop text of 11 points and 100% (his mockup of 30 November 2026). The
// Scan width is the owner's own too: 26 pixels less than the measured 90.
constexpr int buttonHeight = 31;
constexpr int scanWidth = 64;
// Every button but Scan is square (the owner): as wide as it is high; the reference program's were 29 wide.
constexpr int buttonWidth = buttonHeight;
// The Scan icon is larger than the others.
constexpr int scanIconPixels = 32;

// Its keys come from Settings > Keyboard shortcuts (applyKeys). Its text in the language in use, also after a change;
// without a text, the caller sets it.
QAction* command(MainWindow* owner, const char* text, const QString& icon = {})
{
    auto* action = new QAction(owner);
    if (text != nullptr) {
        showTranslated(owner, [action, text] { action->setText(MainWindow::tr(text)); });
    }
    if (!icon.isEmpty()) {
        action->setIcon(toolbarIcon(icon));
    }
    return action;
}

QAction* tick(MainWindow* owner, const char* text, bool ticked)
{
    auto* action = new QAction(owner);
    showTranslated(owner, [action, text] { action->setText(MainWindow::tr(text)); });
    action->setCheckable(true);
    action->setChecked(ticked);
    return action;
}

} // namespace

void MainWindow::makeActions()
{
    MainActions& a = m_actions;
    a.scanFromFile = command(this, QT_TR_NOOP("Scan from file..."));
    a.loadFavorites = command(this, QT_TR_NOOP("Load favorites..."), QStringLiteral("favorites"));
    a.saveAs = command(this, QT_TR_NOOP("Save as..."), QStringLiteral("save"));
    a.printPreview = command(this, QT_TR_NOOP("Print preview..."), QStringLiteral("print-preview"));
    a.print = command(this, QT_TR_NOOP("Print..."), QStringLiteral("print"));
    a.exit = command(this, QT_TR_NOOP("Exit"));
    a.expandAll = command(this, QT_TR_NOOP("Expand all"), QStringLiteral("expand-all"));
    a.collapseAll = command(this, QT_TR_NOOP("Collapse all"), QStringLiteral("collapse-all"));
    // Show alive, narrowed by the Only ticks under it (the owner, 4 December 2026).
    a.showAlive = tick(this, QT_TR_NOOP("Show alive"), m_settings.value(QStringLiteral("view/show-alive"), true).toBool());
    a.onlyListening = tick(this, QT_TR_NOOP("Only listening"),
                           m_settings.value(QStringLiteral("view/only-listening"), false).toBool());
    a.onlyRecognized = tick(this, QT_TR_NOOP("Only recognized"),
                            m_settings.value(QStringLiteral("view/only-recognized"), false).toBool());
    a.onlyUnrecognized = tick(this, QT_TR_NOOP("Only unrecognized"),
                              m_settings.value(QStringLiteral("view/only-unrecognized"), false).toBool());
    a.onlySilent = tick(this, QT_TR_NOOP("Only silent"), m_settings.value(QStringLiteral("view/only-silent"), false).toBool());
    a.showDead = tick(this, QT_TR_NOOP("Show dead"), m_settings.value(QStringLiteral("view/show-dead"), true).toBool());
    a.showUnknown = tick(this, QT_TR_NOOP("Show unknown"),
                         m_settings.value(QStringLiteral("view/show-unknown"), false).toBool());
    a.showMiscToolbar = tick(this, QT_TR_NOOP("Show miscellaneous toolbar"), true);
    a.showActionToolbar = tick(this, QT_TR_NOOP("Show action toolbar"), false);
    a.lockToolbars = tick(this, QT_TR_NOOP("Lock toolbars"), m_settings.value(QStringLiteral("view/lock-toolbars"), true).toBool());
    // Ticked at the first start (the owner, 3 December 2026).
    a.fitColumns = tick(this, QT_TR_NOOP("Fit columns"), m_settings.value(QStringLiteral("view/fit-columns"), true).toBool());
    a.showDetails = tick(this, QT_TR_NOOP("Show the Details pane"), false);
    a.options = command(this, QT_TR_NOOP("Options..."), QStringLiteral("options"));
    a.supportPage = command(this, QT_TR_NOOP("Open the support page"), QStringLiteral("support"));
    a.keyboardShortcuts = command(this, QT_TR_NOOP("Keyboard shortcuts..."));
    a.about = command(this, QT_TR_NOOP("About..."), QStringLiteral("about"));
    a.scan = command(this, nullptr, QStringLiteral("scan"));
    a.pause = command(this, QT_TR_NOOP("Pause"), QStringLiteral("pause"));
    a.pause->setCheckable(true);
    a.pause->setEnabled(false);
    a.subnetThis = command(this, QT_TR_NOOP("IP"), QStringLiteral("subnet-this"));
    a.subnetClassC = command(this, QT_TR_NOOP("C"), QStringLiteral("subnet-class-c"));
    // Scan becomes Stop while a scan runs (showScanning).
    showTranslated(this, [this] {
        m_actions.scan->setText(isScanning() ? tr("Stop") : tr("Scan"));
        m_actions.subnetThis->setToolTip(tr("Subnet of this machine will be scanned"));
        m_actions.subnetClassC->setToolTip(tr("Subnet of class \"C\" will be scanned"));
    });
    a.explore = command(this, QT_TR_NOOP("Explore"), QStringLiteral("explore"));
    a.http = command(this, QT_TR_NOOP("HTTP"), QStringLiteral("http"));
    a.https = command(this, QT_TR_NOOP("HTTPS"), QStringLiteral("https"));
    a.ftp = command(this, QT_TR_NOOP("FTP"), QStringLiteral("ftp"));
    a.rdp = command(this, QT_TR_NOOP("RDP"), QStringLiteral("rdp"));
    a.wakeOnLan = command(this, QT_TR_NOOP("Wake-On-LAN"), QStringLiteral("wake-on-lan"));
    // The Details pane comes with the device actions (ROADMAP.md, S9).
    a.showDetails->setEnabled(false);

    connect(a.exit, &QAction::triggered, this, &QWidget::close);
    connect(a.options, &QAction::triggered, this, [this] { showSettings(); });
    connect(a.supportPage, &QAction::triggered, this, [] { QDesktopServices::openUrl(QUrl(supportPage)); });
    connect(a.about, &QAction::triggered, this, [this] { showAbout(); });
    connect(a.keyboardShortcuts, &QAction::triggered, this,
            [this] { showSettings()->showSection(settings_sections::shortcuts); });
    connect(a.expandAll, &QAction::triggered, this, [this] { currentView()->setExpandAll(true); });
    connect(a.collapseAll, &QAction::triggered, this, [this] { currentView()->setExpandAll(false); });
    using Kind = DeviceFilterModel::Kind;
    const std::tuple<QAction*, Kind, QString> filters[] = {
        {a.showAlive, Kind::Alive, QStringLiteral("view/show-alive")},
        {a.onlyListening, Kind::Listening, QStringLiteral("view/only-listening")},
        {a.onlyRecognized, Kind::Recognized, QStringLiteral("view/only-recognized")},
        {a.onlyUnrecognized, Kind::Unrecognized, QStringLiteral("view/only-unrecognized")},
        {a.onlySilent, Kind::Silent, QStringLiteral("view/only-silent")},
        {a.showDead, Kind::Dead, QStringLiteral("view/show-dead")},
        {a.showUnknown, Kind::Unknown, QStringLiteral("view/show-unknown")}};
    for (const auto& [action, kind, key] : filters) {
        connect(action, &QAction::toggled, this, [this, kind, key](bool shown) {
            setShown(kind, shown);
            m_settings.setValue(key, shown);
        });
    }
    // Never greyed (the owner, 4 December 2026): ticking an item ticks the items above it; unticking one unticks the
    // items below it, so the menu always shows what is filtered.
    const auto above = [](QAction* lower, QAction* upper) {
        connect(lower, &QAction::toggled, upper, [upper](bool on) {
            if (on) {
                upper->setChecked(true);
            }
        });
        connect(upper, &QAction::toggled, lower, [lower](bool on) {
            if (!on) {
                lower->setChecked(false);
            }
        });
    };
    above(a.onlyListening, a.showAlive);
    above(a.onlySilent, a.showAlive);
    above(a.onlyRecognized, a.onlyListening);
    above(a.onlyUnrecognized, a.onlyListening);
}

CAboutBox* MainWindow::showAbout()
{
    if (m_about == nullptr) {
        // The shared About window (application-requirements.md, chapter 16): the program's scaling and the theme's
        // frame colour; its group frames use CAboutBox's own 4 px corners.
        CAboutBox::setScaling([](int pixelsAtFullSize) { return scaledSize(pixelsAtFullSize); });
        CAboutBox::setFrameColour([] { return themeColour(ThemeColour::Frame); });
        CAboutBox::Program program;
        program.displayName = QStringLiteral("Chrono IP Scanner");
        program.version = programVersion();
        program.firstReleaseYear = 2026;
        program.repositoryUrl = repositoryPage.toString();
        program.icon = programIcon();
        program.licenseFile = licenseFilePath();
        m_about = new CAboutBox(program, this);
        m_about->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_about, &QObject::destroyed, this, [this] { m_about = nullptr; });
        whenScaled(m_about, [about = m_about] { about->rescale(); });
        // It always checks, even when Settings > General says Never (section 11.6). A found update is offered in its
        // own box (offerUpdate); the box shows the other answers itself, also in a new language.
        connect(m_about, &CAboutBox::checkForUpdateRequested, m_updater, &Updater::checkNow);
        const auto showAnswer = [this, about = m_about] {
            using State = Updater::State;
            const State state = m_updater->state();
            const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                             || state == State::NotInstalled;
            about->setUpdateAnswer(own ? m_updater->message() : QString());
        };
        connect(m_updater, &Updater::stateChanged, m_about, showAnswer);
        showTranslated(m_about, showAnswer);
        // Its size at 100% and its place as it was left; the first time centred on the main window (section 2.3).
        takeOverGeometry(m_about, m_settings, QStringLiteral("about/geometry"), QStringLiteral("about/place"));
        new WindowPlace(m_about, m_settings, QStringLiteral("about/place"));
        m_about->show();
    }
    m_about->raise();
    m_about->activateWindow();
    return m_about;
}

void MainWindow::makeMenus()
{
    const MainActions& a = m_actions;
    QMenu* file = menuBar()->addMenu(QString());
    file->addAction(a.scanFromFile);
    file->addSeparator();
    file->addAction(a.loadFavorites);
    file->addAction(a.saveAs);
    file->addSeparator();
    file->addAction(a.printPreview);
    file->addAction(a.print);
    file->addSeparator();
    file->addAction(a.exit);

    QMenu* view = menuBar()->addMenu(QString());
    // Layered (the owner, 5 December 2026): Only listening and Only silent one step in under Show alive, Only
    // recognized and Only unrecognized two steps in under Only listening; the program's own style draws the steps.
    indentMenuItem(a.onlyListening, 1);
    indentMenuItem(a.onlyRecognized, 2);
    indentMenuItem(a.onlyUnrecognized, 2);
    indentMenuItem(a.onlySilent, 1);
    view->addAction(a.expandAll);
    view->addAction(a.collapseAll);
    view->addSeparator();
    view->addAction(a.showAlive);
    view->addAction(a.onlyListening);
    view->addAction(a.onlyRecognized);
    view->addAction(a.onlyUnrecognized);
    view->addAction(a.onlySilent);
    view->addAction(a.showDead);
    view->addAction(a.showUnknown);
    view->addSeparator();
    view->addAction(a.showMiscToolbar);
    view->addAction(a.showActionToolbar);
    view->addSeparator();
    view->addAction(a.lockToolbars);
    view->addAction(a.fitColumns);
    view->addSeparator();
    view->addAction(a.showDetails);

    QMenu* settings = menuBar()->addMenu(QString());
    settings->addAction(a.options);

    QMenu* help = menuBar()->addMenu(QString());
    help->addAction(a.supportPage);
    help->addAction(a.keyboardShortcuts);
    help->addAction(a.about);
    showTranslated(this, [file, view, settings, help] {
        file->setTitle(tr("&File"));
        view->setTitle(tr("&View"));
        settings->setTitle(tr("&Settings"));
        help->setTitle(tr("&Help"));
    });
}

void MainWindow::makeToolbars()
{
    const MainActions& a = m_actions;
    m_miscToolbar = addToolBar(QString());
    m_miscToolbar->setObjectName(QStringLiteral("miscellaneous-toolbar"));
    m_miscToolbar->addAction(a.scan);
    m_miscToolbar->addAction(a.pause);
    m_miscToolbar->addSeparator();
    m_miscToolbar->addAction(a.subnetThis);
    m_miscToolbar->addAction(a.subnetClassC);
    m_miscToolbar->addSeparator();
    m_miscToolbar->addAction(a.expandAll);
    m_miscToolbar->addAction(a.collapseAll);
    m_miscToolbar->addSeparator();
    m_actionToolbar = addToolBar(QString());
    showTranslated(this, [this] {
        m_miscToolbar->setWindowTitle(tr("Miscellaneous"));
        m_actionToolbar->setWindowTitle(tr("Actions"));
    });
    m_actionToolbar->setObjectName(QStringLiteral("action-toolbar"));
    for (QAction* action : {a.explore, a.http, a.https, a.ftp, a.rdp, a.wakeOnLan}) {
        m_actionToolbar->addAction(action);
    }
    m_actionToolbar->hide();
    // The Scan button is large and carries its word beside its icon (B4).
    auto* scanButton = qobject_cast<QToolButton*>(m_miscToolbar->widgetForAction(a.scan));
    scanButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    // Every toolbar button keeps its button frame, not only under the mouse (the owner, Q25): Qt draws toolbar
    // buttons flat by default.
    for (QToolBar* bar : {m_miscToolbar, m_actionToolbar}) {
        for (QAction* action : bar->actions()) {
            if (auto* button = qobject_cast<QToolButton*>(bar->widgetForAction(action))) {
                button->setAutoRaise(false);
            }
        }
    }
    setScaledIconSize(m_miscToolbar, iconPixels);
    setScaledIconSize(m_actionToolbar, iconPixels);
    const auto fitButtons = [this, scanButton] {
        scanButton->setIconSize(QSize(scaledSize(scanIconPixels), scaledSize(scanIconPixels)));
        // The owner's width holds "Scan"; a language whose Scan or Stop is wider widens the button by that much, so
        // the word is never cut off.
        const QFontMetricsF words(scanButton->font());
        const double widest = std::max(words.horizontalAdvance(tr("Scan")), words.horizontalAdvance(tr("Stop")));
        const double beyond = (widest - words.horizontalAdvance(QStringLiteral("Scan"))) * 100.0 / programScale();
        scanButton->setFixedSize(placedSize(scanWidth + std::max(0, qCeil(beyond))), placedSize(buttonHeight));
        for (QToolBar* bar : {m_miscToolbar, m_actionToolbar}) {
            for (QAction* action : bar->actions()) {
                QWidget* button = bar->widgetForAction(action);
                if (!action->isSeparator() && button != nullptr && button != scanButton) {
                    button->setFixedSize(placedSize(buttonWidth), placedSize(buttonHeight));
                }
            }
        }
    };
    whenScaled(this, fitButtons);
    // Scan or Stop in another language may be wider.
    showTranslated(this, fitButtons);

    connect(a.showMiscToolbar, &QAction::toggled, m_miscToolbar, &QToolBar::setVisible);
    connect(a.showActionToolbar, &QAction::toggled, m_actionToolbar, &QToolBar::setVisible);
    connect(m_miscToolbar, &QToolBar::visibilityChanged, a.showMiscToolbar, [this](bool shown) {
        if (!isMinimized() && isVisible()) {
            m_actions.showMiscToolbar->setChecked(shown);
        }
    });
    connect(m_actionToolbar, &QToolBar::visibilityChanged, a.showActionToolbar, [this](bool shown) {
        if (!isMinimized() && isVisible()) {
            m_actions.showActionToolbar->setChecked(shown);
        }
    });
    const auto lock = [this](bool locked) {
        m_miscToolbar->setMovable(!locked);
        m_actionToolbar->setMovable(!locked);
        m_settings.setValue(QStringLiteral("view/lock-toolbars"), locked);
    };
    lock(a.lockToolbars->isChecked());
    connect(a.lockToolbars, &QAction::toggled, this, lock);
}

QAction* MainWindow::actionNamed(const QString& id) const
{
    const MainActions& a = m_actions;
    static const QHash<QString, QAction* MainActions::*> named = {
        {QStringLiteral("scan_from_file"), &MainActions::scanFromFile},
        {QStringLiteral("load_favorites"), &MainActions::loadFavorites},
        {QStringLiteral("save_as"), &MainActions::saveAs},
        {QStringLiteral("print_preview"), &MainActions::printPreview},
        {QStringLiteral("print"), &MainActions::print},
        {QStringLiteral("exit"), &MainActions::exit},
        {QStringLiteral("expand_all"), &MainActions::expandAll},
        {QStringLiteral("collapse_all"), &MainActions::collapseAll},
        {QStringLiteral("show_alive"), &MainActions::showAlive},
        {QStringLiteral("only_listening"), &MainActions::onlyListening},
        {QStringLiteral("only_recognized"), &MainActions::onlyRecognized},
        {QStringLiteral("only_unrecognized"), &MainActions::onlyUnrecognized},
        {QStringLiteral("only_silent"), &MainActions::onlySilent},
        {QStringLiteral("show_dead"), &MainActions::showDead},
        {QStringLiteral("show_unknown"), &MainActions::showUnknown},
        {QStringLiteral("show_misc_toolbar"), &MainActions::showMiscToolbar},
        {QStringLiteral("show_action_toolbar"), &MainActions::showActionToolbar},
        {QStringLiteral("lock_toolbars"), &MainActions::lockToolbars},
        {QStringLiteral("fit_columns"), &MainActions::fitColumns},
        {QStringLiteral("show_details"), &MainActions::showDetails},
        {QStringLiteral("options"), &MainActions::options},
        {QStringLiteral("support_page"), &MainActions::supportPage},
        {QStringLiteral("keyboard_shortcuts"), &MainActions::keyboardShortcuts},
        {QStringLiteral("about"), &MainActions::about},
        {QStringLiteral("scan"), &MainActions::scan},
        {QStringLiteral("pause"), &MainActions::pause},
        {QStringLiteral("subnet_this"), &MainActions::subnetThis},
        {QStringLiteral("subnet_class_c"), &MainActions::subnetClassC},
        {QStringLiteral("explore"), &MainActions::explore},
        {QStringLiteral("ping"), &MainActions::ping},
        {QStringLiteral("tracert"), &MainActions::tracert},
        {QStringLiteral("telnet"), &MainActions::telnet},
        {QStringLiteral("ssh"), &MainActions::ssh},
        {QStringLiteral("http"), &MainActions::http},
        {QStringLiteral("https"), &MainActions::https},
        {QStringLiteral("ftp"), &MainActions::ftp},
        {QStringLiteral("rdp"), &MainActions::rdp},
        {QStringLiteral("wake_on_lan"), &MainActions::wakeOnLan},
        {QStringLiteral("copy_all"), &MainActions::copyAll},
        {QStringLiteral("copy_shares"), &MainActions::copyShares},
        {QStringLiteral("copy_name"), &MainActions::copyName},
        {QStringLiteral("copy_ip"), &MainActions::copyIp},
        {QStringLiteral("copy_group"), &MainActions::copyGroup},
        {QStringLiteral("copy_manufacturer"), &MainActions::copyManufacturer},
        {QStringLiteral("copy_mac"), &MainActions::copyMac},
        {QStringLiteral("rescan"), &MainActions::rescan},
        {QStringLiteral("save_selected"), &MainActions::saveSelected},
        {QStringLiteral("add_to_favorites"), &MainActions::addToFavorites},
        {QStringLiteral("delete_favorite"), &MainActions::deleteFavorite},
        {QStringLiteral("rename"), &MainActions::rename},
        {QStringLiteral("edit_comment"), &MainActions::editComment},
        {QStringLiteral("shut_down"), &MainActions::shutDown},
        {QStringLiteral("abort_shut_down"), &MainActions::abortShutDown}};
    const auto found = named.constFind(id);
    return found != named.cend() ? a.*(found.value()) : nullptr;
}

void MainWindow::applyKeys()
{
    for (const ActionKeys& one : storedKeys(m_settings)) {
        QAction* action = actionNamed(one.id);
        if (action == nullptr) {
            continue;
        }
        // On the window itself too, so the keys of the commands that are only in the right-click menu or on a
        // hidden toolbar work everywhere in it.
        if (!QWidget::actions().contains(action)) {
            addAction(action);
        }
        // The menu shows the first key (the owner, 5 December 2026).
        action->setShortcuts(one.keys);
        action->setShortcutContext(Qt::WindowShortcut);
    }
}

} // namespace chrono_ip_scanner
