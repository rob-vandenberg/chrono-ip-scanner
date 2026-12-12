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
#include "c_message_box.h"

#include "app_links.h"
#include "details_pane.h"
#include "device_filter_model.h"
#include "device_list_model.h"
#include "device_tools.h"
#include "device_view.h"
#include "language_switch.h"
#include "remote_shutdown.h"
#include "share_properties.h"
#include "shutdown_dialog.h"
#include "toolbar_icon.h"

#include <QClipboard>
#include <QPointer>
#include <QGuiApplication>
#include <QMenu>
#include <QProcess>
#include <QSettings>
#include <QTabWidget>
#include <QToolButton>

#include <functional>
#ifdef Q_OS_WIN
#include <thread>
#endif

// --- Version ------------------------------------------------------------
// main_window_actions.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.3.114: A service opens its default app link; its right-click menu lists every app link, the default bold (changelist BZ)
// v1.3.111: The actions of the right-click menu follow a change of language (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.108: The Copy items are actions; a key does what the menu item would do (changelist BS)
// v1.2.105: Windows (D-017): shutdown through Windows' own shutdown.exe, as the named user
// v1.2.90: The (i) on the tab bar opens the Details pane with the View tick; Print and Save beside it
// v1.0.32: Service rows: open HTTP, HTTPS, FTP, SSH, Telnet and RDP by double-click or menu; Copy address on every one
// v0.0.10: Shut down and Abort shut down
// v0.0.9: Initial release: the right-click menus, Tools, Copy, Rescan, favorites, Rename, Edit comment, Details

namespace chrono_ip_scanner {

namespace {

const QString keptGroup = QStringLiteral("devices/");

QString keyFor(const Device& device)
{
    // The settings file keeps "/" as a separator; a MAC address and an IP address hold none.
    return keptGroup + deviceKey(device);
}

// Runs a Samba command apart from the window; says what went wrong when it fails or is not installed.
void runInBackground(const ToolCommand& command, const QString& address, QWidget* parent,
                     const std::function<void()>& afterwards = {})
{
    auto* process = new QProcess(parent);
    process->setProcessEnvironment(command.environment);
    process->setProgram(command.program);
    process->setArguments(command.arguments);
    QObject::connect(process, &QProcess::errorOccurred, parent, [process, parent, afterwards](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
#ifdef Q_OS_WIN
            CMessageBox::warning(parent, QStringLiteral("Chrono IP Scanner"),
                                 MainWindow::tr("Windows' shutdown.exe could not be started, so this cannot be done."));
#else
            CMessageBox::warning(parent, QStringLiteral("Chrono IP Scanner"),
                                 MainWindow::tr("The Samba tools (net) are not installed, so this cannot be done."));
#endif
            if (afterwards) {
                afterwards();
            }
            process->deleteLater();
        }
    });
    QObject::connect(process, &QProcess::finished, parent, [process, parent, address, afterwards](int code, QProcess::ExitStatus status) {
        if (afterwards) {
            afterwards();
        }
        if (status != QProcess::NormalExit || code != 0) {
            const QString answer = toolText(process->readAllStandardError() + process->readAllStandardOutput()).trimmed();
            CMessageBox::warning(parent, QStringLiteral("Chrono IP Scanner"),
                                 //: %1 is the IP address of the computer, %2 the answer of the shutdown tool
                                 MainWindow::tr("%1 did not accept it.\n\n%2").arg(address, answer));
        }
        process->deleteLater();
    });
    process->start();
}

// Its text in the language in use, also after a change.
QAction* command(MainWindow* owner, const char* text, const QString& icon = {})
{
    auto* action = new QAction(owner);
    showTranslated(owner, [action, text] { action->setText(MainWindow::tr(text)); });
    if (!icon.isEmpty()) {
        action->setIcon(toolbarIcon(icon));
    }
    return action;
}

} // namespace

void MainWindow::makeDeviceActions()
{
    MainActions& a = m_actions;
    a.ping = command(this, QT_TR_NOOP("Ping"));
    a.tracert = command(this, QT_TR_NOOP("Tracert"));
    a.telnet = command(this, QT_TR_NOOP("Telnet"));
    a.ssh = command(this, QT_TR_NOOP("SSH"));
    a.rescan = command(this, QT_TR_NOOP("Rescan"));
    a.saveSelected = command(this, QT_TR_NOOP("Save as..."), QStringLiteral("save"));
    a.addToFavorites = command(this, QT_TR_NOOP("Add to favorites"));
    a.deleteFavorite = command(this, QT_TR_NOOP("Delete"));
    a.rename = command(this, QT_TR_NOOP("Rename"));
    a.editComment = command(this, QT_TR_NOOP("Edit comment"));
    a.shutDown = command(this, QT_TR_NOOP("Shut down..."));
    a.abortShutDown = command(this, QT_TR_NOOP("Abort shut down"));
    a.copyAll = command(this, QT_TR_NOOP("All"));
    a.copyShares = command(this, QT_TR_NOOP("Shared folders"));
    a.copyName = command(this, QT_TR_NOOP("Name"));
    a.copyIp = command(this, QT_TR_NOOP("IP"));
    a.copyGroup = command(this, QT_TR_NOOP("NetBIOS group"));
    a.copyManufacturer = command(this, QT_TR_NOOP("Manufacturer"));
    a.copyMac = command(this, QT_TR_NOOP("MAC address"));
    const std::pair<QAction*, QString> copies[] = {
        {a.copyAll, QStringLiteral("all")},   {a.copyShares, QStringLiteral("shares")},
        {a.copyName, QStringLiteral("name")}, {a.copyIp, QStringLiteral("ip")},
        {a.copyGroup, QStringLiteral("group")}, {a.copyManufacturer, QStringLiteral("manufacturer")},
        {a.copyMac, QStringLiteral("mac")}};
    for (const auto& [action, what] : copies) {
        connect(action, &QAction::triggered, this, [this, what] { copy(what); });
    }

    const std::pair<QAction*, DeviceTool> tools[] = {
        {a.ping, DeviceTool::Ping}, {a.tracert, DeviceTool::Tracert}, {a.telnet, DeviceTool::Telnet},
        {a.ssh, DeviceTool::Ssh},   {a.http, DeviceTool::Http},       {a.https, DeviceTool::Https},
        {a.ftp, DeviceTool::Ftp},   {a.rdp, DeviceTool::Rdp},         {a.wakeOnLan, DeviceTool::WakeOnLan}};
    for (const auto& [action, tool] : tools) {
        connect(action, &QAction::triggered, this, [this, tool] { runOnSelected(static_cast<int>(tool)); });
    }
    connect(a.explore, &QAction::triggered, this, [this] {
        for (const Device& device : selectedDevices()) {
            explore(device, {}, this);
        }
    });
    connect(a.rescan, &QAction::triggered, this, [this] {
        QList<quint32> addresses;
        for (const Device& device : selectedDevices()) {
            addresses.append(device.address.toIPv4Address());
        }
        scanAddresses(addresses, &currentModel());
    });
    // A key does what the menu item would do: Add to favorites is on the Results tab only, Delete on the Favorites
    // tab only (B7.5).
    connect(a.addToFavorites, &QAction::triggered, this, [this] {
        if (!isFavoritesShown()) {
            addToFavorites(selectedDevices());
        }
    });
    connect(a.shutDown, &QAction::triggered, this, [this] {
        const QList<Device> chosen = selectedDevices();
        if (chosen.isEmpty()) {
            return;
        }
        ShutdownDialog options(this);
        if (options.exec() != QDialog::Accepted) {
            return;
        }
        for (const Device& device : chosen) {
            const ShutdownRequest request = options.request(device.address.toString());
#ifdef Q_OS_WIN
            // Windows (D-017): as the user named in the dialog box, connected first, apart from the window, which
            // must not freeze while an unreachable computer keeps Windows waiting; the connection ends afterwards.
            std::thread([request, window = QPointer<MainWindow>(this)] {
                const QString refused = connectAsUser(request);
                QMetaObject::invokeMethod(qApp, [request, window, refused] {
                    if (window == nullptr) {
                        disconnectUser(request);
                        return;
                    }
                    if (!refused.isEmpty()) {
                        CMessageBox::warning(window, QStringLiteral("Chrono IP Scanner"),
                                             //: %1 is the IP address of the computer, %2 the answer of Windows
                                             tr("%1 did not accept it.\n\n%2").arg(request.address, refused));
                        return;
                    }
                    runInBackground(shutdownCommand(request), request.address, window,
                                    [request] { disconnectUser(request); });
                });
            }).detach();
#else
            runInBackground(shutdownCommand(request), request.address, this);
#endif
        }
    });
    connect(a.abortShutDown, &QAction::triggered, this, [this] {
        for (const Device& device : selectedDevices()) {
            runInBackground(abortShutdownCommand(device.address.toString()), device.address.toString(), this);
        }
    });
    connect(a.deleteFavorite, &QAction::triggered, this, [this] {
        if (!isFavoritesShown()) {
            return;
        }
        for (const Device& device : selectedDevices()) {
            m_favoritesModel->removeDevice(m_favoritesModel->rowOf(device.address));
        }
    });
    const auto editCell = [this](int column) {
        DeviceView* view = currentView();
        const QModelIndex at = view->currentIndex();
        if (at.isValid() && !at.parent().isValid()) {
            view->edit(at.siblingAtColumn(column));
        }
    };
    connect(a.rename, &QAction::triggered, this, [editCell] { editCell(DeviceListModel::Name); });
    connect(a.editComment, &QAction::triggered, this, [editCell] { editCell(DeviceListModel::Comments); });

    for (DeviceView* view : {m_resultsView, m_favoritesView}) {
        view->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(view, &QWidget::customContextMenuRequested, this, &MainWindow::showContextMenu);
        connect(view->selectionModel(), &QItemSelectionModel::selectionChanged, this, &MainWindow::showSelection);
        connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::showSelection);
        // A double-click on a device does what its menu's first item does: Explore (B6.8); on a service the Tools
        // open, it opens that service (B7).
        connect(view, &QAbstractItemView::doubleClicked, this, [this, view](const QModelIndex& index) {
            if (!index.parent().isValid()) {
                m_actions.explore->trigger();
                return;
            }
            const auto* filter = qobject_cast<const QSortFilterProxyModel*>(view->model());
            const QModelIndex source = filter->mapToSource(index);
            const Device* device = currentModel().deviceOf(source);
            if (device == nullptr
                || static_cast<DeviceListModel::RowKind>(source.data(DeviceListModel::KindRole).toInt())
                       != DeviceListModel::RowKind::Service) {
                return;
            }
            const DeviceService service = device->services.value(source.data(DeviceListModel::DetailRole).toInt());
            openService(*device, service, m_settings, this);
        });
    }
    for (DeviceListModel* model : {m_resultsModel, m_favoritesModel}) {
        connect(model, &DeviceListModel::deviceEdited, this, &MainWindow::keepEdited);
    }
    for (DetailsPane* details : {m_resultsDetails, m_favoritesDetails}) {
        connect(details, &DetailsPane::serviceOpened, this, [this](const Device& device, const DeviceService& service) {
            openService(device, service, m_settings, this);
        });
        connect(details, &DetailsPane::shareOpened, this,
                [this](const Device& device, const QString& share) { explore(device, share, this); });
    }
    a.showDetails->setEnabled(true);
    // View > Show the Details pane and the (i) on the tab bar are one switch; the panes follow the (i) (B3).
    a.showDetails->setChecked(m_detailsButton->isChecked());
    connect(a.showDetails, &QAction::toggled, m_detailsButton, &QToolButton::setChecked);
    connect(m_detailsButton, &QToolButton::toggled, this, [this](bool open) {
        m_actions.showDetails->setChecked(open);
        showDetailsButtons();
    });
    connect(m_detailsPrint, &QToolButton::clicked, this, [this] { emit detailsPane()->printRequested(); });
    connect(m_detailsSave, &QToolButton::clicked, this, [this] { emit detailsPane()->saveRequested(); });
    showSelection();
}

void MainWindow::showDetailsButtons()
{
    const bool open = m_detailsButton->isChecked();
    const bool any = detailsPane()->device().has_value();
    for (QToolButton* button : {m_detailsPrint, m_detailsSave}) {
        button->setVisible(open);
        button->setEnabled(any);
    }
}

QList<Device> MainWindow::selectedDevices() const
{
    QList<Device> devices;
    QList<QHostAddress> seen;
    DeviceView* view = currentView();
    for (const QModelIndex& index : view->selectionModel()->selectedRows()) {
        const QModelIndex source = qobject_cast<const QSortFilterProxyModel*>(view->model())->mapToSource(index);
        const Device* device = currentModel().deviceOf(source);
        if (device != nullptr && !seen.contains(device->address)) {
            seen.append(device->address);
            devices.append(*device);
        }
    }
    return devices;
}

DetailsPane* MainWindow::detailsPane() const
{
    return isFavoritesShown() ? m_favoritesDetails : m_resultsDetails;
}

void MainWindow::showSelection()
{
    const QList<Device> chosen = selectedDevices();
    const bool any = !chosen.isEmpty();
    for (QAction* action : {m_actions.explore, m_actions.http, m_actions.https, m_actions.ftp, m_actions.rdp,
                            m_actions.wakeOnLan}) {
        action->setEnabled(any);
    }
    detailsPane()->showDevice(any ? std::optional<Device>(chosen.first()) : std::nullopt);
    showDetailsButtons();
}

void MainWindow::runOnSelected(int tool)
{
    for (const Device& device : selectedDevices()) {
        runTool(static_cast<DeviceTool>(tool), device, m_settings, this);
    }
}

void MainWindow::addToFavorites(const QList<Device>& devices)
{
    for (const Device& device : devices) {
        m_favoritesModel->putDevice(device);
    }
}

void MainWindow::keepEdited(const Device& device)
{
    const QString key = keyFor(device);
    m_settings.setValue(key + QStringLiteral("/name"), device.givenName);
    m_settings.setValue(key + QStringLiteral("/comment"), device.comment);
    // The same device in the other list gets the same name and comment.
    DeviceListModel* other = sender() == m_resultsModel ? m_favoritesModel : m_resultsModel;
    const int row = other->rowOf(device.address);
    if (row >= 0) {
        Device twin = other->devices().at(row);
        if (twin.givenName != device.givenName || twin.comment != device.comment) {
            twin.givenName = device.givenName;
            twin.comment = device.comment;
            other->putDevice(twin);
        }
    }
    detailsPane()->showDevice(device);
}

void MainWindow::putKept(Device& device) const
{
    const QString key = keyFor(device);
    if (device.givenName.isEmpty()) {
        device.givenName = m_settings.value(key + QStringLiteral("/name")).toString();
    }
    if (device.comment.isEmpty()) {
        device.comment = m_settings.value(key + QStringLiteral("/comment")).toString();
    }
}

void MainWindow::copy(const QString& what)
{
    // Nothing chosen: the clipboard keeps what it has (a key with no device chosen).
    const QList<Device> chosen = selectedDevices();
    if (chosen.isEmpty()) {
        return;
    }
    QStringList lines;
    for (const Device& device : chosen) {
        if (what == QLatin1String("all")) {
            lines.append(QStringList({shownName(device), device.address.toString(), device.netbiosGroup,
                                      device.manufacturer, device.mac, device.comment})
                             .join(QLatin1Char('\t')));
        } else if (what == QLatin1String("shares")) {
            for (const DeviceShare& share : device.shares) {
                lines.append(shareAddress(device, share.name));
            }
        } else if (what == QLatin1String("name")) {
            lines.append(shownName(device));
        } else if (what == QLatin1String("ip")) {
            lines.append(device.address.toString());
        } else if (what == QLatin1String("group")) {
            lines.append(device.netbiosGroup);
        } else if (what == QLatin1String("manufacturer")) {
            lines.append(device.manufacturer);
        } else if (what == QLatin1String("mac")) {
            lines.append(device.mac);
        }
    }
    QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
}

QMenu* MainWindow::menuFor(const QModelIndex& index)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto* filter = qobject_cast<const QSortFilterProxyModel*>(currentView()->model());
    const QModelIndex source = filter->mapToSource(index);
    const Device* found = currentModel().deviceOf(source);
    if (found == nullptr) {
        return menu;
    }
    const Device device = *found;
    const auto kind = static_cast<DeviceListModel::RowKind>(source.data(DeviceListModel::KindRole).toInt());
    const int detail = source.data(DeviceListModel::DetailRole).toInt();
    QFont bold = menu->font();
    bold.setBold(true);

    if (kind == DeviceListModel::RowKind::Share) {
        // A shared folder or printer: Explore, Copy path, Properties (B7).
        const DeviceShare share = device.shares.value(detail);
        QAction* open = menu->addAction(toolbarIcon(QStringLiteral("explore")), tr("Explore"),
                                        this, [this, device, share] { explore(device, share.name, this); });
        open->setFont(bold);
        menu->addAction(tr("Copy path"), this, [device, share] {
            QGuiApplication::clipboard()->setText(shareAddress(device, share.name));
        });
        menu->addAction(tr("Properties"), this, [this, device, share] {
            ShareProperties properties(device, share, this);
            properties.exec();
        });
        return menu;
    }
    if (kind == DeviceListModel::RowKind::Service) {
        // A service: every app link that opens it, its default first and bold (topic Q195); without one the service
        // itself, where the Tools open it; then Copy address.
        const DeviceService service = device.services.value(detail);
        const QList<AppLink> links = appLinksFor(service, m_settings);
        for (const AppLink& link : links) {
            QAction* open = menu->addAction(link.name, this,
                                            [this, device, service, link] { startAppLink(link, device, service, this); });
            if (link.key == links.first().key) {
                open->setFont(bold);
                menu->setDefaultAction(open);
            }
        }
        if (const std::optional<DeviceTool> tool = links.isEmpty() ? toolFor(service.kind) : std::nullopt) {
            QAction* open = menu->addAction(toolbarIcon(serviceKindName(service.kind).toLower()),
                                            serviceKindName(service.kind), this, [this, device, service, tool] {
                                                runTool(*tool, device, m_settings, this, service.port);
                                            });
            open->setFont(bold);
            menu->setDefaultAction(open);
        }
        menu->addAction(tr("Copy address"), this, [device, service] {
            QGuiApplication::clipboard()->setText(serviceAddress(device, service));
        });
        return menu;
    }

    const MainActions& a = m_actions;
    // Explore is the menu's default: drawn bold, and what a double-click does.
    menu->addAction(a.explore);
    menu->setDefaultAction(a.explore);
    QMenu* tools = menu->addMenu(tr("Tools"));
    for (QAction* action : {a.ping, a.tracert, a.telnet, a.ssh, a.http, a.https, a.ftp, a.rdp, a.wakeOnLan}) {
        tools->addAction(action);
    }
    menu->addSeparator();
    QMenu* copying = menu->addMenu(tr("Copy"));
    copying->addAction(a.copyAll);
    copying->addSeparator();
    copying->addAction(a.copyShares);
    copying->addSeparator();
    copying->addAction(a.copyName);
    copying->addAction(a.copyIp);
    copying->addAction(a.copyGroup);
    copying->addAction(a.copyManufacturer);
    copying->addAction(a.copyMac);
    menu->addAction(a.rescan);
    menu->addAction(a.saveSelected);
    menu->addSeparator();
    // On the Favorites tab Add to favorites is Delete (B7.5).
    menu->addAction(isFavoritesShown() ? a.deleteFavorite : a.addToFavorites);
    menu->addAction(a.rename);
    menu->addAction(a.editComment);
    QMenu* advanced = menu->addMenu(tr("Advanced"));
    advanced->addAction(a.shutDown);
    advanced->addAction(a.abortShutDown);
    return menu;
}

void MainWindow::showContextMenu(const QPoint& at)
{
    DeviceView* view = currentView();
    const QModelIndex index = view->indexAt(at);
    if (!index.isValid()) {
        return;
    }
    if (!view->selectionModel()->isRowSelected(index.row(), index.parent())) {
        view->setCurrentIndex(index);
    }
    menuFor(index)->popup(view->viewport()->mapToGlobal(at));
}

} // namespace chrono_ip_scanner
