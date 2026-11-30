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

#include "device_list_model.h"
#include "ip_ranges.h"
#include "local_network.h"
#include "manufacturers.h"
#include "range_box.h"
#include "settings/section_scanning.h"
#include "toolbar_icon.h"

#include <QMessageBox>
#include <QProgressBar>
#include <QSettings>
#include <QTabBar>
#include <QTabWidget>

// --- Version ------------------------------------------------------------
// main_window_scan.cpp 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Rescan of chosen devices; kept names and comments
// v0.0.8: Settings > Performance and Misc
// v0.0.7: Names, NetBIOS group, user, date, services and shares of every device
// v0.0.6: Initial release: Scan, Stop, Pause, the IP and C buttons, the progress

namespace chrono_ip_scanner {

namespace {

const QString rangesKey = QStringLiteral("scan/ranges");

} // namespace

void MainWindow::makeScan()
{
    m_scanner = new Scanner(this);
    connect(m_scanner, &Scanner::probed, this, &MainWindow::showProbed);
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
            QMessageBox::warning(this, windowTitle(), parsed.error);
            m_rangeBox->setFocus();
            return;
        }
        addresses = parsed.addresses;
        m_settings.setValue(rangesKey, m_rangeBox->text().trimmed());
    }
    scanAddresses(addresses, isFavoritesShown() ? m_favoritesModel : m_resultsModel);
}

void MainWindow::scanAddresses(const QList<quint32>& addresses, DeviceListModel* model)
{
    if (addresses.isEmpty() || isScanning()) {
        return;
    }
    m_scanned = model;
    ScanOptions options;
    options.highAccuracy = m_settings.value(scan_settings::highAccuracy, true).toBool();
    options.parallel = scan_settings::parallelFor(m_settings.value(scan_settings::speed, scan_settings::standardSpeed).toInt());
    options.netbiosCharset = m_settings.value(scan_settings::netbiosCharset, scan_settings::standardCharset).toString().toLatin1();
    const auto resource = [this](const char* key, bool byDefault) {
        return m_settings.value(QStringLiteral("resources/") + QLatin1String(key), byDefault).toBool();
    };
    options.shares = resource("shares", options.shares);
    options.http = resource("http", options.http);
    options.https = resource("https", options.https);
    options.ftp = resource("ftp", options.ftp);
    options.netbiosGroup = resource("netbios-group", options.netbiosGroup);
    options.user = resource("user", options.user);
    options.rdp = resource("rdp", options.rdp);
    options.date = resource("date", options.date);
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
        // A device that answered before, or a favorite, is dead now; one never seen is unknown (B6.5).
        const bool known = row >= 0 && (device.status != DeviceStatus::Unknown || m_scanned == m_favoritesModel);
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
    if (!scanning) {
        m_actions.pause->setChecked(false);
    }
    m_actions.subnetThis->setEnabled(!scanning);
    m_actions.subnetClassC->setEnabled(!scanning);
    m_rangeBox->setEnabled(!scanning && !isFavoritesShown());
    m_tabs->tabBar()->setEnabled(!scanning);
    m_progress->setVisible(scanning);
    m_percent = scanning ? 0 : -1;
    showStatus();
}

} // namespace chrono_ip_scanner
