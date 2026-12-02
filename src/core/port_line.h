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

#include "service_type.h"

#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// port_line.h 1.1.69

// --- Version history ----------------------------------------------------
// v1.1.69: The service type takes the place of the catalogue
// v1.1.65: Initial release: the port line of a service, and now of a fingerprint too

namespace chrono_ip_scanner {

// One line of ports of a service or of a fingerprint's default ports: "22, 25, 8876-8889" on TCP.
struct PortLine
{
    QString ports{};
    ServiceProtocol protocol = ServiceProtocol::Tcp;

    bool operator==(const PortLine&) const = default;
};

// "TCP", "UDP", "TCP+UDP".
QString protocolText(ServiceProtocol protocol);
std::optional<ServiceProtocol> protocolFromText(const QString& text);

} // namespace chrono_ip_scanner
