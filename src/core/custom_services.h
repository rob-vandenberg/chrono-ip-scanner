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

#include "service_catalog.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// custom_services.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

class QSettings;

namespace chrono_ip_scanner {

// One line of ports of a service of the person's own: "22, 25, 8876-8889" on TCP.
struct CustomPortLine
{
    QString ports{};
    ServiceProtocol protocol = ServiceProtocol::Tcp;
};

// A service of the person's own, in Settings > Custom services (REQUIREMENTS.md, B10.5).
struct CustomService
{
    QString name{};
    QString group{}; // may be empty
    bool on = true;
    QList<CustomPortLine> lines{};

    // Why the service cannot be asked for yet (no name, ports that are not right); empty when it can.
    QString problem() const;
    // The lowest port of its lines; 0 when it has none that is right.
    quint16 lowestPort() const;
};

// "TCP", "UDP", "TCP+UDP".
QString protocolName(ServiceProtocol protocol);
std::optional<ServiceProtocol> protocolFromName(const QString& name);

// The file Export... writes and Import... reads:
// {"program": "Chrono IP Scanner", "format": 1, "services": [{"name", "group", "on", "ports": [{"ports", "protocol"}]}]}
QByteArray customServicesToJson(const QList<CustomService>& services);
// Nothing when the file is not such a file; then `why` says what is wrong with it.
std::optional<QList<CustomService>> customServicesFromJson(const QByteArray& json, QString* why);

// Import... with Add: a service of the same name (in any letter case) is replaced where it stands; the others are
// added at the end.
QList<CustomService> addCustomServices(const QList<CustomService>& mine, const QList<CustomService>& added);

// The list as the settings file keeps it.
QList<CustomService> readCustomServices(const QSettings& settings);
void writeCustomServices(QSettings& settings, const QList<CustomService>& services);
// The group the list lives in, which Delete stored data removes.
inline const QString customServicesGroup = QStringLiteral("custom-services");

} // namespace chrono_ip_scanner
