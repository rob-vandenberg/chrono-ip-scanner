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

#include "remote_shutdown.h"

// --- Version ------------------------------------------------------------
// remote_shutdown.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release

namespace chrono_ip_scanner {

namespace {

ToolCommand withCredentials(QStringList arguments, bool authenticate, const QString& user, const QString& password)
{
    ToolCommand command{.program = QStringLiteral("net"), .arguments = {}, .environment = QProcessEnvironment::systemEnvironment()};
    if (authenticate && !user.isEmpty()) {
        arguments << QStringLiteral("-U") << user;
        command.environment.insert(QStringLiteral("PASSWD"), password);
    } else {
        // Without a user name: as a guest, never asking for a password on a terminal nobody sees.
        arguments << QStringLiteral("-N");
    }
    command.arguments = arguments;
    return command;
}

} // namespace

ToolCommand shutdownCommand(const ShutdownRequest& request)
{
    QStringList arguments{QStringLiteral("rpc"), QStringLiteral("shutdown"), QStringLiteral("-I"), request.address,
                          QStringLiteral("-t"), QString::number(std::max(0, request.timeoutSeconds))};
    if (!request.message.isEmpty()) {
        arguments << QStringLiteral("-C") << request.message;
    }
    if (request.forced) {
        arguments << QStringLiteral("-f");
    }
    if (request.reboot) {
        arguments << QStringLiteral("-r");
    }
    return withCredentials(arguments, request.authenticate, request.user, request.password);
}

ToolCommand abortShutdownCommand(const QString& address)
{
    return withCredentials({QStringLiteral("rpc"), QStringLiteral("abortshutdown"), QStringLiteral("-I"), address},
                           false, {}, {});
}

} // namespace chrono_ip_scanner
