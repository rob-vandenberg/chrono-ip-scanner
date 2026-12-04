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

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <optional>

// --- Version ------------------------------------------------------------
// device_tools.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: App links: identify, appValues, appLinksFor, startAppLink, openService; Tools open the default app link (changelist BZ)
// v1.0.34: SSH, Telnet and RDP open at the port that answered
// v1.0.32: toolFor; a service on its own port opens at that port
// v0.0.9: Initial release

class QSettings;
class QWidget;

namespace chrono_ip_scanner {

struct AppLink;
struct ServiceList;

// The commands of Tools and of the action toolbar (REQUIREMENTS.md, B7.2), and Explore (B7.1). Each says so in a
// dialog box over parent when the program it needs is not on the computer.
enum class DeviceTool { Ping, Tracert, Telnet, Ssh, Http, Https, Ftp, Rdp, WakeOnLan };

// `port`: the port of the service row it was opened from (HTTP on 8080, SSH on 2222); 0 for the standard port.
// Telnet, SSH, HTTP, HTTPS and FTP open the default app link of the device's service of that kind, or of the type's
// own service when the device has none; without an app link as before app links (B7.2).
void runTool(DeviceTool tool, const Device& device, QSettings& settings, QWidget* parent, quint16 port = 0);
// The tool that opens a service of this kind (B7): HTTP, HTTPS, FTP, SSH, Telnet, RDP; nothing for any other.
std::optional<DeviceTool> toolFor(DeviceService::Kind kind);
// The named service of Settings > Profiles, Services a found service is (by its name; a fingerprint by what it
// recognized), and its service type; an empty key when no named service has its name.
struct ServiceIdentity
{
    QString key{};
    QString type{};
};
ServiceIdentity identify(const DeviceService& service, const ServiceList& list);
// The values of a device and one of its services for an app link's command line: {ip}, {port}, {url} and the rest.
QHash<QString, QString> appValues(const Device& device, const DeviceService& service);
// The app links that open the service, its default first, then the others by name.
QList<AppLink> appLinksFor(const DeviceService& service, QSettings& settings);
// Starts the app link for the device's service; says so in a dialog box over parent when it does not start.
void startAppLink(const AppLink& link, const Device& device, const DeviceService& service, QWidget* parent);
// A double-click on a service (B7): its default app link; without one, as Tools opens it; nothing for any other.
void openService(const Device& device, const DeviceService& service, QSettings& settings, QWidget* parent);
// Opens the device's shared folders, or one of them, in the file manager.
void explore(const Device& device, const QString& share, QWidget* parent);
// The address of a share as the file manager and the clipboard take it: smb://192.0.2.5/Pictures.
QString shareAddress(const Device& device, const QString& share);
// The address a web or file service is opened at: http://192.0.2.5/, https://..., ftp://...
QUrl serviceUrl(const Device& device, DeviceService::Kind kind, quint16 port = 0);
// The command that runs a program in a terminal window, with the terminal found on this computer; empty when none.
QStringList inTerminal(const QStringList& command);

} // namespace chrono_ip_scanner
