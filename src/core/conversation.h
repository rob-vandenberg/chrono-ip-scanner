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

#include "fingerprint.h"

#include <QString>

#include <atomic>
#include <optional>

// --- Version ------------------------------------------------------------
// conversation.h 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: What the SHOW steps found
// v1.1.60: Initial release

namespace chrono_ip_scanner {

// How a port that holds the fingerprint's conversation to the end was talked to.
struct Recognition
{
    bool secure = false; // encrypted (TLS) rather than plain
    bool web = false;    // the conversation asked for a web page: the port is HTTP or HTTPS
    QString banner{};    // the server's name from the last GET's or POST's answer, when it gave one
    QString shown{};     // what the SHOW steps found, shown after the service's name; empty when none found anything
};

// Holds the fingerprint's conversation with the port (REQUIREMENTS.md, B10.6): encrypted when the port answers that
// way, else plain; every step waits at most `milliseconds`. Nothing when a step fails, the port does not answer, or
// Stop was pressed.
std::optional<Recognition> converse(quint32 address, quint16 port, const Fingerprint& fingerprint, int milliseconds,
                                    const std::atomic<bool>& stopped);

} // namespace chrono_ip_scanner
