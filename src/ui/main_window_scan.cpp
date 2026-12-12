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

#include "device_list_model.h"
#include "ip_ranges.h"
#include "local_network.h"
#include "manufacturers.h"
#include "range_box.h"
#include "scan_profiles.h"
#include "service_probe.h"
#include "settings/section_scanning.h"
#include "toolbar_icon.h"

#include <QComboBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QTabBar>
#include <QTabWidget>

// --- Version ------------------------------------------------------------
// main_window_scan.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.108: Rescan greyed while a scan runs, for its key as for the menu
// v1.2.89: Scan empties the Results list when the scan starts
// v1.2.97: A device keeps whether its ports were asked; a favorite that does not answer a Results scan is dead
// v1.1.69: The open ports of the fingerprints show before their conversations end
// v1.0.38: The Profile dropdown is greyed while a scan runs; a scan that can take long asks first
// v1.0.36: What a scan asks comes from the chosen profile
// v1.0.32: The services of Settings > Services and Custom services
// v0.0.9: Rescan of chosen devices; kept names and comments
// v0.0.8: Settings > Performance and Misc
// v0.0.7: Names, NetBIOS group, user, date, services and shares of every device
// v0.0.6: Initial release: Scan, Stop, Pause, the IP and C buttons, the progress

namespace chrono_ip_scanner {

namespace {

// Above five minutes a scan asks first.
constexpr int longScan = 5 * 60;

const QString rangesKey = QStringLiteral("scan/ranges");

} // namespace

void MainWindow::makeScan()
{
    m_scanner = new Scanner(this);
    connect(m_scanner, &Scanner::probed, this, &MainWindow::showProbed);
    connect(m_scanner, &Scanner::found, this, &MainWindow::showProbed);
    connect(m_scanner, &Scanner::progress, this, &MainWindow::showProgress);
    connect(m_scanner, &Scanner::finished, this, &MainWindow::showScanEnded);
    connect(m_actions.scan, &QAction::triggered, this, [this] {
        if (isScanning()) {
            stopScan();
        } else {
            startScan();
        }
    });
    connect(m_actions.pause, &QAction::toggled, this, [this](bool paused) { m_scanner->setPaused(paused); });
    connect(m_actions.subnetThis, &QAction::triggered, this, [this] { m_rangeBox->setText(thisMachineSubnet()); });
    connect(m_actions.subnetClassC, &QAction::triggered, this, [this] { m_rangeBox->setText(classCSubnet()); });
    connect(m_rangeBox, &QLineEdit::returnPressed, this, [this] {
        if (!isScanning()) {
            startScan();
        }
    });
    // The ranges scanned last; at the very first start, the network of this computer (B5.2).
    m_rangeBox->setText(m_settings.contains(rangesKey) ? m_settings.value(rangesKey).toString() : thisMachineSubnet());
}

bool MainWindow::isScanning() const
{
    return m_scanner != nullptr && m_scanner->isRunning();
}

void MainWindow::startScan()
{
    QList<quint32> addresses;
    if (isFavoritesShown()) {
        for (const Device& device : m_favoritesModel->devices()) {
            addresses.append(device.address.toIPv4Address());
        }
    } else {
        const ParsedRanges parsed = parseRanges(m_rangeBox->text());
        if (!parsed.error.isEmpty()) {
            CMessageBox::warning(this, windowTitle(), parsed.error);
            m_rangeBox->setFocus();
            return;
        }
        addresses = parsed.addresses;
        m_settings.setValue(rangesKey, m_rangeBox->text().trimmed());
    }
    // Scan of the ranges starts from an empty Results list; the favorites are rescanned in their list (B4, B5.4).
    scanAddresses(addresses, isFavoritesShown() ? m_favoritesModel : m_resultsModel, !isFavoritesShown());
}

void MainWindow::scanAddresses(const QList<quint32>& addresses, DeviceListModel* model, bool emptyFirst)
{
    if (addresses.isEmpty() || isScanning()) {
        return;
    }
    m_scanned = model;
    ScanOptions options;
    options.highAccuracy = m_settings.value(scan_settings::highAccuracy, true).toBool();
    options.parallel = scan_settings::parallelFor(m_settings.value(scan_settings::speed, scan_settings::standardSpeed).toInt());
    options.netbiosCharset = m_settings.value(scan_settings::netbiosCharset, scan_settings::standardCharset).toString().toLatin1();
    // What every living device is asked: the chosen profile (B10.3).
    const ScanSetup setup = readScanSetup(m_settings);
    const ScanProfile profile = chosenProfile(m_settings);
    options.shares = profile.shares;
    options.netbiosGroup = profile.netbiosGroup;
    options.user = profile.user;
    options.date = profile.date;
    options.services = requestsFor(profile, setup.services);
    // A scan that can take long asks first (B5.7).
    const int seconds = estimatedSeconds(static_cast<int>(addresses.size()), options);
    if (seconds > longScan) {
        const QString time = seconds >= 2 * 3600 ? tr("%n hour(s)", nullptr, seconds / 3600)
                                                 : tr("%n minute(s)", nullptr, (seconds + 59) / 60);
        CMessageBox ask(CMessageBox::Question, tr("Scan"),
                        //: %n is the number of ports, %1 the number of addresses (as "%n address(es)"), %2 the time
                        tr("This scan asks %n port(s) on every device that answers, of %1, and can take up to about %2. "
                           "Scan anyway?",
                           nullptr, static_cast<int>(options.services.size()))
                            .arg(tr("%n address(es)", nullptr, static_cast<int>(addresses.size())), time),
                        CMessageBox::Cancel, this);
        QPushButton* scan = ask.addButton(tr("Scan"), CMessageBox::AcceptRole);
        ask.setDefaultButton(scan);
        ask.exec();
        if (ask.clickedButton() != scan) {
            m_scanned = nullptr;
            return;
        }
    }
    if (emptyFirst) {
        model->clear();
        showStatus();
        showListActions();
    }
    showScanning(true);
    m_scanner->start(addresses, options);
}

void MainWindow::stopScan()
{
    m_scanner->stop();
}

void MainWindow::showProbed(const ProbeResult& result)
{
    if (m_scanned == nullptr) {
        return;
    }
    const QHostAddress address(result.address);
    const int row = m_scanned->rowOf(address);
    Device device = row >= 0 ? m_scanned->devices().at(row) : Device{};
    device.address = address;
    if (result.alive) {
        device.status = DeviceStatus::Alive;
    } else {
        // A device that answered before, or a favorite, is dead now; one never seen is unknown (B6.5). A favorite
        // counts as known in a Results scan too, by its address (the owner, 4 December 2026).
        const bool favorite = m_favoritesModel->rowOf(address) >= 0;
        const bool known = (row >= 0 && device.status != DeviceStatus::Unknown) || favorite;
        device.status = known ? DeviceStatus::Dead : DeviceStatus::Unknown;
    }
    if (!result.mac.isEmpty()) {
        device.mac = result.mac;
        device.manufacturer = Manufacturers::carried().of(result.mac);
    }
    if (result.alive) {
        device.name = result.name;
        device.netbiosGroup = result.netbiosGroup;
        device.user = result.user;
        device.date = result.date;
        device.services = result.services;
        device.shares = result.shares;
        device.portsAsked = result.portsAsked;
    }
    putKept(device);
    m_scanned->putDevice(device);
}

void MainWindow::showProgress(int done, int total)
{
    m_progress->setRange(0, std::max(total, 1));
    m_progress->setValue(done);
    m_percent = total > 0 ? done * 100 / total : 0;
    showStatus();
}

void MainWindow::showScanEnded()
{
    showScanning(false);
    m_scanned = nullptr;
}

void MainWindow::showScanning(bool scanning)
{
    // Scan becomes Stop while a scan runs (B4); the range box, the tabs and IP and C are greyed (B5.5).
    m_actions.scan->setText(scanning ? tr("Stop") : tr("Scan"));
    m_actions.scan->setIcon(toolbarIcon(scanning ? QStringLiteral("stop") : QStringLiteral("scan")));
    m_actions.pause->setEnabled(scanning);
    // Greyed in the right-click menu, and its key does nothing, while a scan runs.
    m_actions.rescan->setEnabled(!scanning);
    if (!scanning) {
        m_actions.pause->setChecked(false);
    }
    m_actions.subnetThis->setEnabled(!scanning);
    m_actions.subnetClassC->setEnabled(!scanning);
    m_rangeBox->setEnabled(!scanning && !isFavoritesShown());
    m_profile->setEnabled(!scanning);
    m_tabs->tabBar()->setEnabled(!scanning);
    m_progress->setVisible(scanning);
    m_percent = scanning ? 0 : -1;
    showStatus();
}

} // namespace chrono_ip_scanner
