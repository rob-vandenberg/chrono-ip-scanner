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
#include "service_catalog.h"

#include <QList>
#include <QString>

// --- Version ------------------------------------------------------------
// service_type.h 1.0.34

// --- Version history ----------------------------------------------------
// v1.0.34: Initial release

namespace chrono_ip_scanner {

// The language a service speaks (REQUIREMENTS.md, B10.4): it decides how the service is asked, on whatever port,
// and which tool opens it. Generic only checks whether something answers.
struct ServiceType
{
    QString key{};  // "smtp"; "generic"
    QString name{}; // "SMTP"; "Generic"
    quint16 port = 0; // its usual port; 0 for Generic
    ServiceProtocol protocol = ServiceProtocol::Tcp; // its usual protocol
    ServiceAsk ask = ServiceAsk::Connect;
    DeviceService::Kind kind = DeviceService::Kind::Other; // the tool that opens it
};

// Generic first, then the known types.
const QList<ServiceType>& serviceTypes();
// The type of the key; Generic for a key it does not know.
const ServiceType& serviceType(const QString& key);
// The type whose usual port it is; Generic for any other port.
const ServiceType& typeForPort(quint16 port);

} // namespace chrono_ip_scanner
