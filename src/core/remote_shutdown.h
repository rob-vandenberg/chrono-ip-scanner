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
// remote_shutdown.h 1.2.105

// --- Version history ----------------------------------------------------
// v1.2.105: Windows (D-017): shutdown through Windows' own shutdown.exe, as the named user
// v0.0.10: Initial release

namespace chrono_ip_scanner {

// Shut down... of a Windows computer (REQUIREMENTS.md, B7.7): on Linux through Samba's net rpc, on Windows through its
// own shutdown.exe (D-017).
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

// Windows: with "Use Windows authentication" and a user name, connects to the computer as that user first, so
// shutdown.exe acts as them; the password goes to Windows directly, never on a command line. Linux: nothing to do.
// Returns Windows' own words when the connection is refused, else nothing.
QString connectAsUser(const ShutdownRequest& request);
// What the shutdown tool wrote, as text: Linux tools write in the locale's encoding, Windows' console tools in the
// console's own (OEM) code page, so "Zugriff verweigert" reads right on a German Windows (D-017).
QString toolText(const QByteArray& output);

// Windows: ends the connection connectAsUser made. Linux: nothing to do.
void disconnectUser(const ShutdownRequest& request);

} // namespace chrono_ip_scanner
