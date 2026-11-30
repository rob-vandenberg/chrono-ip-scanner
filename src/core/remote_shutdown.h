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

#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// remote_shutdown.h 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release

namespace chrono_ip_scanner {

// Shut down... of a Windows computer (REQUIREMENTS.md, B7.7), through Samba's net rpc.
struct ShutdownRequest
{
    QString address{};
    bool authenticate = false; // "Use Windows authentication": with the user name and password below
    QString user{};
    QString password{};
    int timeoutSeconds = 60;
    QString message{};
    bool forced = false;
    bool reboot = false;
};

// The command and its environment: the password travels in the environment (PASSWD), never on the command line,
// where every user of the computer could read it.
struct ToolCommand
{
    QString program;
    QStringList arguments;
    QProcessEnvironment environment;
};

ToolCommand shutdownCommand(const ShutdownRequest& request);
ToolCommand abortShutdownCommand(const QString& address);

} // namespace chrono_ip_scanner
