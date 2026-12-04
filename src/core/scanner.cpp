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

#include "scanner.h"

#include "arp_table.h"
#include "name_lookup.h"
#include "resource_probe.h"
#include "probe.h"
#include "service_probe.h"

#include <QMetaObject>
#include <QPointer>
#include <QScopeGuard>
#include <QThread>

#include <algorithm>
#include <functional>

// --- Version ------------------------------------------------------------
// scanner.cpp 1.2.97

// --- Version history ----------------------------------------------------
// v1.2.94: Each scan its own threads: a scan right after Stop never waits for the stopped one (the owner)
// v1.2.97: portsAsked: set when the profile's ports or shares were asked to the end
// v1.1.69: A device shows the open ports of its fingerprints before their conversations end
// v1.0.38: estimatedSeconds: how long a scan can take at most
// v1.0.32: The services through the service probe, as many ports at once as the speed leaves room for
// v0.0.8: The NetBIOS charset
// v0.0.7: Names and resources of every living device
// v0.0.6: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int quickWait = 500;      // milliseconds for an echo, at normal accuracy
constexpr int carefulWait = 1000;   // at high accuracy
constexpr int carefulTries = 2;
constexpr int knockWait = 400;      // for a TCP knock
// The ports most devices keep open: web, Windows sharing, SSH.
constexpr quint16 knockPorts[] = {80, 443, 445, 139, 22};
constexpr int pauseStep = 50;
constexpr int serviceWait = 1500;  // for a service's answer
constexpr int toolWait = 5000;     // for the Samba tools

// What a living device offers, as far as the options ask (B6.7, B10.3).
void askResources(ProbeResult& result, const ScanOptions& options, int ports, const std::atomic<bool>& stopped,
                  const std::function<void(const ProbeResult&)>& early)
{
    const quint32 address = result.address;
    result.name = dnsName(address);
    if (stopped.load()) {
        return;
    }
    const NetbiosNames netbios = netbiosNames(address, serviceWait, options.netbiosCharset);
    if (result.name.isEmpty()) {
        result.name = netbios.name;
    }
    if (options.netbiosGroup) {
        result.netbiosGroup = netbios.group;
    }
    if (options.user) {
        result.user = netbios.user;
    }
    if (!options.services.isEmpty() && !stopped.load()) {
        // The open ports of the fingerprints show before their conversations (B10.6).
        result.services = askServices(address, options.services, serviceWait, ports, stopped,
                                      [&result, &early](const QList<DeviceService>& found) {
                                          ProbeResult sofar = result;
                                          sofar.services = found;
                                          early(sofar);
                                      });
    }
    if (options.shares && !stopped.load()) {
        result.shares = sharesOf(address, toolWait);
    }
    if (options.date && !stopped.load()) {
        result.date = dateOf(address, toolWait);
    }
    // A profile without ports (Quick) asks none: such a device is neither listening nor silent (the owner).
    result.portsAsked = (!options.services.isEmpty() || options.shares) && !stopped.load();
}

ProbeResult ask(quint32 address, const ScanOptions& options, int ports, const std::atomic<bool>& stopped,
                const std::function<void(const ProbeResult&)>& early)
{
    const bool highAccuracy = options.highAccuracy;
    ProbeResult result{.address = address};
    const int tries = highAccuracy ? carefulTries : 1;
    for (int attempt = 0; attempt < tries && !result.alive && !stopped.load(); ++attempt) {
        result.alive = answersPing(address, highAccuracy ? carefulWait : quickWait);
    }
    if (highAccuracy) {
        for (const quint16 port : knockPorts) {
            if (result.alive || stopped.load()) {
                break;
            }
            result.alive = answersTcp(address, port, knockWait);
        }
    }
    // The echo or the knock made the computer learn the MAC address of a device on its own network, even of one
    // that answered neither.
    result.mac = readArpTable().value(address);
    if (!result.mac.isEmpty()) {
        result.alive = true;
    }
    if (result.alive && !stopped.load()) {
        askResources(result, options, ports, stopped, early);
    }
    return result;
}

} // namespace

int estimatedSeconds(int addresses, const ScanOptions& options)
{
    const int parallel = std::clamp(options.parallel, 1, 256);
    const int atOnce = portsAtOnce(parallel);
    const auto count = [&options](bool tcp) {
        return static_cast<int>(std::count_if(options.services.cbegin(), options.services.cend(), [tcp](const ServiceRequest& each) {
            return tcp ? each.protocol != ServiceProtocol::Udp : each.protocol != ServiceProtocol::Tcp;
        }));
    };
    const int batches = (count(true) + atOnce - 1) / atOnce + (count(false) + atOnce - 1) / atOnce;
    // The alive check, the names, then the services batch by batch, then the Samba tools.
    const int alive = options.highAccuracy ? carefulTries * carefulWait + 5 * knockWait : quickWait;
    const int perDevice = alive + 2 * serviceWait + batches * serviceWait + (options.shares ? toolWait : 0)
                          + (options.date ? toolWait : 0);
    const int rounds = (std::max(addresses, 0) + parallel - 1) / parallel;
    return static_cast<int>(static_cast<qint64>(rounds) * perDevice / 1000);
}

Scanner::Scanner(QObject* parent)
    : QObject(parent)
{
    qRegisterMetaType<ProbeResult>();
}

Scanner::~Scanner()
{
    // Closing: the checks still running end their step; nothing is left behind.
    m_state->stopped = true;
    m_state->paused = false;
    m_pool->clear();
    m_pool->waitForDone();
    for (const std::unique_ptr<QThreadPool>& ending : m_ending) {
        ending->waitForDone();
    }
}

void Scanner::start(const QList<quint32>& addresses, const ScanOptions& options)
{
    stop();
    // The stopped scan's checks end their step on their own threads, and their answers are dropped (they belong to
    // another state); the new scan gets threads of its own at once (the owner, 3 December 2026).
    if (m_pool->activeThreadCount() > 0) {
        m_ending.push_back(std::move(m_pool));
        m_pool = std::make_unique<QThreadPool>();
    }
    std::erase_if(m_ending, [](const std::unique_ptr<QThreadPool>& ending) { return ending->activeThreadCount() == 0; });
    if (m_state->running.load() > 0) {
        m_endingStates.push_back(m_state);
    }
    std::erase_if(m_endingStates, [](const std::shared_ptr<State>& ending) { return ending->running.load() == 0; });
    m_state = std::make_shared<State>();
    m_running = true;
    m_done = 0;
    m_total = static_cast<int>(addresses.size());
    m_pool->setMaxThreadCount(std::clamp(options.parallel, 1, 256));
    emit progress(0, m_total);
    if (addresses.isEmpty()) {
        m_running = false;
        emit finished();
        return;
    }
    const QPointer<Scanner> self(this);
    // The devices asked at the same time share the files the program may open (B10.2).
    const int ports = portsAtOnce(m_pool->maxThreadCount());
    const std::vector<std::shared_ptr<State>> before = m_endingStates;
    for (const quint32 address : addresses) {
        const std::shared_ptr<State> state = m_state;
        m_pool->start([self, state, before, address, options, ports] {
            ++state->running;
            const auto done = qScopeGuard([state] { --state->running; });
            // A stopped scan's checks end their step first: only then does this one open its files.
            for (const std::shared_ptr<State>& ending : before) {
                while (ending->running.load() > 0 && !state->stopped.load()) {
                    QThread::msleep(pauseStep);
                }
            }
            while (state->paused.load() && !state->stopped.load()) {
                QThread::msleep(pauseStep);
            }
            if (state->stopped.load()) {
                return;
            }
            const auto early = [self, state](const ProbeResult& sofar) {
                QMetaObject::invokeMethod(self, [self, state, sofar] {
                    if (self != nullptr && state == self->m_state && self->m_running) {
                        emit self->found(sofar);
                    }
                }, Qt::QueuedConnection);
            };
            const ProbeResult result = ask(address, options, ports, state->stopped, early);
            if (state->stopped.load()) {
                return;
            }
            QMetaObject::invokeMethod(self, [self, state, result] {
                if (self != nullptr && state == self->m_state) {
                    self->report(result);
                }
            }, Qt::QueuedConnection);
        });
    }
}

void Scanner::report(const ProbeResult& result)
{
    if (!m_running) {
        return;
    }
    ++m_done;
    emit probed(result);
    emit progress(m_done, m_total);
    if (m_done >= m_total) {
        m_running = false;
        emit finished();
    }
}

void Scanner::stop()
{
    m_state->stopped = true;
    m_state->paused = false;
    m_pool->clear();
    if (m_running) {
        m_running = false;
        emit finished();
    }
}

void Scanner::setPaused(bool paused)
{
    m_state->paused = paused;
}

} // namespace chrono_ip_scanner
