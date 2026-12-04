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

#include "device.h"
#include "service_probe.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QThreadPool>

#include <atomic>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// scanner.h 1.2.97

// --- Version history ----------------------------------------------------
// v1.2.94: Each scan its own threads: a scan right after Stop starts at once
// v1.2.97: ProbeResult.portsAsked: whether the device's ports were asked
// v1.1.69: found: what a device has shown so far
// v1.0.40: Comments point at the renumbered requirement sections
// v1.0.38: estimatedSeconds: how long a scan can take at most
// v1.0.32: The services of Settings > Services and Custom services
// v0.0.8: The NetBIOS charset; 16 addresses at a time at the standard speed
// v0.0.7: Names and resources of every living device
// v0.0.6: Initial release

namespace chrono_ip_scanner {

// How a scan runs (REQUIREMENTS.md, B10.2): Settings > Performance.
struct ScanOptions
{
    bool highAccuracy = true; // asks every address more than once and in more ways: slower
    int parallel = 16;        // addresses asked at the same time: the Scanning speed slider
    QByteArray netbiosCharset = "windows-1252";
    // Settings > Resources (B10.3), at the reference program's defaults.
    bool shares = true;
    bool netbiosGroup = true;
    bool user = false;
    bool date = false;
    // The services the chosen profile ticks (B10.3, B10.4): one request per port.
    QList<ServiceRequest> services{};
};

// How long a scan of this many addresses can take at most, in seconds: every address alive, every port silent
// (B5.7).
int estimatedSeconds(int addresses, const ScanOptions& options);

// What one address answered.
struct ProbeResult
{
    quint32 address = 0;
    bool alive = false;
    QString mac{}; // from the computer's ARP table, for addresses on its own network
    QString name{};
    QString netbiosGroup{};
    QString user{};
    QString date{};
    QList<DeviceService> services{};
    QList<DeviceShare> shares{};
    // The profile's ports (or shares) were asked to the end: with no row found, the device is silent.
    bool portsAsked = false;
};

// Asks every address whether it is there (B6.5): an ICMP echo, then (high accuracy) a TCP knock on the ports most
// devices keep open, and the ARP table, which also knows devices that answer neither. Runs on a pool of threads;
// the results come back on the thread that made the scanner.
class Scanner : public QObject
{
    Q_OBJECT

public:
    explicit Scanner(QObject* parent = nullptr);
    ~Scanner() override;

    void start(const QList<quint32>& addresses, const ScanOptions& options);
    // Ends the scan; addresses already asked still report.
    void stop();
    void setPaused(bool paused);
    bool isRunning() const { return m_running; }
    bool isPaused() const { return m_state->paused.load(); }

signals:
    void probed(const chrono_ip_scanner::ProbeResult& result);
    // What a device has shown so far, while its fingerprints' conversations still run; probed follows.
    void found(const chrono_ip_scanner::ProbeResult& result);
    void progress(int done, int total);
    void finished();

private:
    struct State
    {
        std::atomic<bool> stopped{false};
        std::atomic<bool> paused{false};
        std::atomic<int> running{0}; // checks of this scan on a thread now
    };

    void report(const ProbeResult& result);

    // The scan's threads; a stopped scan's threads finish their step in m_ending, never waited for on this thread.
    std::unique_ptr<QThreadPool> m_pool = std::make_unique<QThreadPool>();
    std::vector<std::unique_ptr<QThreadPool>> m_ending;
    // The stopped scans whose checks still run: a new scan's checks wait for them, on their own threads, so the scans
    // together never open more files than one may (B10.2).
    std::vector<std::shared_ptr<State>> m_endingStates;
    std::shared_ptr<State> m_state = std::make_shared<State>();
    bool m_running = false;
    int m_done = 0;
    int m_total = 0;
};

} // namespace chrono_ip_scanner

Q_DECLARE_METATYPE(chrono_ip_scanner::ProbeResult)
