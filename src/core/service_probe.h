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
#include "service_type.h"
#include "service_list.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <atomic>
#include <functional>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// service_probe.h 1.2.104

// --- Version history ----------------------------------------------------
// v1.2.104: answered: one row per port for the fingerprints
// v1.2.73: requestsOf needs no fingerprint list: the service carries its conversation (D-016)
// v1.1.69: The service type takes the place of the catalogue; askServices shows open fingerprint ports early
// v1.1.60: A request carries its fingerprint
// v1.0.36: chosenServices is gone: the profiles choose (scan_profiles.h)
// v1.0.34: The requests of one service of the services list, asked by its service type
// v1.0.32: Initial release

class QSettings;

namespace chrono_ip_scanner {

// One port a scan asks every living device for (REQUIREMENTS.md, B6.7).
struct ServiceRequest
{
    QString name{};
    DeviceService::Kind kind = DeviceService::Kind::Other;
    quint16 port = 0;
    ServiceProtocol protocol = ServiceProtocol::Tcp;
    ServiceAsk ask = ServiceAsk::Connect; // how it is asked on TCP; on UDP its type's query, else Empty
    Fingerprint fingerprint{}; // the conversation, when ask is Fingerprint
};

// One request per port of a service of Settings > Services (B10.4), each asked as its service type says, on
// whatever port, a service with a conversation as a fingerprint; nothing for a service that is not right.
QList<ServiceRequest> requestsOf(const ServiceEntry& service);

// Asks the device for every requested service, at most `atOnce` ports at the same time, each waiting at most
// `milliseconds`. Returns the services that answered, in the order of the requests; a port asked on TCP and UDP
// gives one service. A fingerprint's port gives its row as soon as it is open, the fingerprint's name added when its
// conversation succeeds; `opened` gets the services found so far before those conversations start.
QList<DeviceService> askServices(quint32 address, const QList<ServiceRequest>& requests, int milliseconds, int atOnce,
                                 const std::atomic<bool>& stopped,
                                 const std::function<void(const QList<DeviceService>&)>& opened = {});

// How many ports one device may ask at the same time when `devices` are asked at the same time: as many as the
// program may open, up to 512. Raises the number of files the program may open to the most the system allows.
int portsAtOnce(int devices);

// Reads what the servers answer; for the tests.
// The first line a server sends, without its number or "+OK": "SSH-2.0-OpenSSH_9.6", "mail.example.com ESMTP".
QString greetingText(const QByteArray& greeting);
// The system description in an SNMP answer.
QString snmpDescription(const QByteArray& answer);
// The questions sent on UDP.
QByteArray udpQuestion(ServiceAsk ask);

// The services found, in the order of the requests (`found` has one place per request). The fingerprints of one
// port make one row: the ones that matched; when none did, the first one's row, "not recognized" once every
// conversation on that port failed.
QList<DeviceService> answered(const QList<ServiceRequest>& requests,
                              const std::vector<std::optional<DeviceService>>& found);

} // namespace chrono_ip_scanner
