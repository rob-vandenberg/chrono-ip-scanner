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

#include "device_tools.h"
#include "c_message_box.h"

#include "app_links.h"
#include "scan_profiles.h"
#include "service_list.h"
#include "service_type.h"
#include "wake_on_lan.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

// --- Version ------------------------------------------------------------
// device_tools.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.3.114: Services and Tools open their default app link; without one as before; the old chosen programs are app links now (changelist BZ)
// v1.3.113: The message sends the person to Settings > Apps (changelist BX)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.105: Windows (D-017): a console window, ping -t, tracert, mstsc, shares as \\address\share
// v1.0.34: SSH, Telnet and RDP open at the port that answered
// v1.0.32: toolFor; a service on its own port opens at that port
// v0.0.9: Initial release

namespace chrono_ip_scanner {

namespace {

void tell(QWidget* parent, const QString& text)
{
    CMessageBox::information(parent, QStringLiteral("Chrono IP Scanner"), text);
}

// Starts it apart from this program; false when it is not on the computer or does not start.
bool start(const QStringList& command)
{
    if (command.isEmpty()
        || (QStandardPaths::findExecutable(command.first()).isEmpty() && !QFileInfo(command.first()).isExecutable())) {
        return false;
    }
    return QProcess::startDetached(command.first(), command.mid(1));
}

QString address(const Device& device)
{
    return device.address.toString();
}

} // namespace

QStringList inTerminal(const QStringList& command)
{
#ifdef Q_OS_WIN
    // Windows (D-017): a console window of its own that stays open, as a terminal does on Linux.
    return QStringList{QStringLiteral("cmd.exe"), QStringLiteral("/c"), QStringLiteral("start"),
                       QStringLiteral("Chrono IP Scanner"), QStringLiteral("cmd.exe"), QStringLiteral("/k")}
           + command;
#else
    // The desktop's own terminal first (Debian and Ubuntu name it x-terminal-emulator), then the common ones.
    const struct
    {
        const char* program;
        const char* run; // the option before the command
    } terminals[] = {{"x-terminal-emulator", "-e"}, {"konsole", "-e"}, {"gnome-terminal", "--"},
                     {"xfce4-terminal", "-x"}, {"mate-terminal", "-x"}, {"lxterminal", "-e"}, {"xterm", "-e"}};
    for (const auto& terminal : terminals) {
        if (!QStandardPaths::findExecutable(QLatin1String(terminal.program)).isEmpty()) {
            return QStringList{QLatin1String(terminal.program), QLatin1String(terminal.run)} + command;
        }
    }
    return {};
#endif
}

QString shareAddress(const Device& device, const QString& share)
{
#ifdef Q_OS_WIN
    // Windows (D-017): the address as Windows writes it, "\\192.0.2.10\Music".
    return QStringLiteral("\\\\") + address(device) + QLatin1Char('\\') + share;
#else
    return QStringLiteral("smb://") + address(device) + QLatin1Char('/') + share;
#endif
}

QUrl serviceUrl(const Device& device, DeviceService::Kind kind, quint16 port)
{
    const QString scheme = kind == DeviceService::Kind::Https ? QStringLiteral("https")
                           : kind == DeviceService::Kind::Ftp ? QStringLiteral("ftp")
                                                              : QStringLiteral("http");
    const quint16 standard = kind == DeviceService::Kind::Https ? 443 : kind == DeviceService::Kind::Ftp ? 21 : 80;
    QUrl url(scheme + QStringLiteral("://") + address(device) + QLatin1Char('/'));
    // The scheme's own port is left out of the address, as a person writes it.
    if (port != 0 && port != standard) {
        url.setPort(port);
    }
    return url;
}

std::optional<DeviceTool> toolFor(DeviceService::Kind kind)
{
    switch (kind) {
    case DeviceService::Kind::Other:
        break;
    case DeviceService::Kind::Http:
        return DeviceTool::Http;
    case DeviceService::Kind::Https:
        return DeviceTool::Https;
    case DeviceService::Kind::Ftp:
        return DeviceTool::Ftp;
    case DeviceService::Kind::Ssh:
        return DeviceTool::Ssh;
    case DeviceService::Kind::Telnet:
        return DeviceTool::Telnet;
    case DeviceService::Kind::Rdp:
        return DeviceTool::Rdp;
    }
    return std::nullopt;
}

void explore(const Device& device, const QString& share, QWidget* parent)
{
#ifdef Q_OS_WIN
    const QUrl url = QUrl::fromLocalFile(shareAddress(device, share));
#else
    const QUrl url(shareAddress(device, share));
#endif
    if (!QDesktopServices::openUrl(url)) {
        //: %1 is the address of the shared folder
        tell(parent,
             QCoreApplication::translate("DeviceTools", "No file manager could open %1.").arg(shareAddress(device, share)));
    }
}

namespace {

// What Tools does where no app link opens the service: the programs as before app links (B7.2).
void runBuiltIn(DeviceTool tool, const Device& device, QWidget* parent, quint16 port)
{
    const QString ip = address(device);
    bool started = true;
    switch (tool) {
    case DeviceTool::Ping:
#ifdef Q_OS_WIN
        // Windows' ping stops after four answers; -t keeps it going, as on Linux.
        started = start(inTerminal({QStringLiteral("ping"), QStringLiteral("-t"), ip}));
#else
        started = start(inTerminal({QStringLiteral("ping"), ip}));
#endif
        break;
    case DeviceTool::Tracert:
#ifdef Q_OS_WIN
        started = start(inTerminal({QStringLiteral("tracert"), ip}));
#else
        started = start(inTerminal({QStringLiteral("traceroute"), ip}));
#endif
        break;
    case DeviceTool::Telnet:
        started = start(inTerminal(port != 0 && port != 23 ? QStringList{QStringLiteral("telnet"), ip, QString::number(port)}
                                                           : QStringList{QStringLiteral("telnet"), ip}));
        break;
    case DeviceTool::Ssh:
        started = start(inTerminal(port != 0 && port != 22
                                       ? QStringList{QStringLiteral("ssh"), QStringLiteral("-p"), QString::number(port), ip}
                                       : QStringList{QStringLiteral("ssh"), ip}));
        break;
    case DeviceTool::Http:
    case DeviceTool::Https:
    case DeviceTool::Ftp: {
        const DeviceService::Kind kind = tool == DeviceTool::Https ? DeviceService::Kind::Https
                                         : tool == DeviceTool::Ftp ? DeviceService::Kind::Ftp
                                                                   : DeviceService::Kind::Http;
        started = QDesktopServices::openUrl(serviceUrl(device, kind, port));
        break;
    }
    case DeviceTool::Rdp: {
        started = false;
        // A port other than RDP's own goes with the address: "192.0.2.10:3390".
        const QString at = port != 0 && port != 3389 ? ip + QLatin1Char(':') + QString::number(port) : ip;
#ifdef Q_OS_WIN
        // Windows (D-017): its own Remote Desktop Connection.
        const QStringList clients[] = {{QStringLiteral("mstsc.exe"), QStringLiteral("/v:") + at}};
#else
        const QStringList clients[] = {{QStringLiteral("xfreerdp3"), QStringLiteral("/v:") + at},
                                       {QStringLiteral("xfreerdp"), QStringLiteral("/v:") + at},
                                       {QStringLiteral("remmina"), QStringLiteral("-c"), QStringLiteral("rdp://") + at},
                                       {QStringLiteral("krdc"), QStringLiteral("rdp://") + at}};
#endif
        for (const QStringList& client : clients) {
            if (start(client)) {
                started = true;
                break;
            }
        }
        if (!started) {
            tell(parent, QCoreApplication::translate("DeviceTools",
                                                     "No RDP program was found. Install one, for example FreeRDP or Remmina."));
            return;
        }
        break;
    }
    case DeviceTool::WakeOnLan:
        if (device.mac.isEmpty()) {
            //: %1 is the IP address of the device
            tell(parent, QCoreApplication::translate("DeviceTools", "The MAC address of %1 is not known, so it cannot be woken.")
                             .arg(ip));
            return;
        }
        if (!sendWakeUp(device.mac)) {
            //: %1 is the MAC address of the device
            tell(parent,
                 QCoreApplication::translate("DeviceTools", "The wake-up packet for %1 could not be sent.").arg(device.mac));
        }
        return;
    }
    if (!started) {
        tell(parent, QCoreApplication::translate(
                         "DeviceTools", "The program for this could not be started. Check Settings > Apps, or install it."));
    }
}

// The kind of service a tool opens; Other for a tool that opens none.
DeviceService::Kind kindOf(DeviceTool tool)
{
    switch (tool) {
    case DeviceTool::Telnet:
        return DeviceService::Kind::Telnet;
    case DeviceTool::Ssh:
        return DeviceService::Kind::Ssh;
    case DeviceTool::Http:
        return DeviceService::Kind::Http;
    case DeviceTool::Https:
        return DeviceService::Kind::Https;
    case DeviceTool::Ftp:
        return DeviceService::Kind::Ftp;
    default:
        return DeviceService::Kind::Other;
    }
}

const ServiceType* typeOfKind(DeviceService::Kind kind)
{
    for (const ServiceType& type : serviceTypes()) {
        if (type.kind == kind && kind != DeviceService::Kind::Other) {
            return &type;
        }
    }
    return nullptr;
}

} // namespace

ServiceIdentity identify(const DeviceService& service, const ServiceList& list)
{
    // A fingerprint that recognized its program is that service; any other row carries its service's name.
    for (const QString& name : {service.recognized.trimmed(), service.name.trimmed()}) {
        if (name.isEmpty()) {
            continue;
        }
        for (const ServiceEntry& entry : list.services) {
            if (entry.name.trimmed() == name) {
                return {.key = entry.key, .type = entry.type};
            }
        }
    }
    // No named service by that name (a row of a type, a saved list): its type alone.
    for (const ServiceType& type : serviceTypes()) {
        if (type.name == service.name) {
            return {.key = {}, .type = type.key};
        }
    }
    const ServiceType* byKind = typeOfKind(service.kind);
    return {.key = {}, .type = byKind != nullptr ? byKind->key : QStringLiteral("generic")};
}

QHash<QString, QString> appValues(const Device& device, const DeviceService& service)
{
    const ServiceType* own = typeOfKind(service.kind);
    const quint16 port = service.port != 0 ? service.port : (own != nullptr ? own->port : 0);
    const bool hasUrl = service.kind == DeviceService::Kind::Http || service.kind == DeviceService::Kind::Https
                        || service.kind == DeviceService::Kind::Ftp;
    const QString portText = port != 0 ? QString::number(port) : QString();
    return {{QStringLiteral("ip"), address(device)},
            {QStringLiteral("name"), shownName(device)},
            {QStringLiteral("mac"), device.mac},
            {QStringLiteral("manufacturer"), device.manufacturer},
            {QStringLiteral("workgroup"), device.netbiosGroup},
            {QStringLiteral("user"), device.user},
            {QStringLiteral("port"), portText},
            {QStringLiteral("service"), !service.recognized.isEmpty() ? service.recognized : serviceName(service)},
            {QStringLiteral("url"), hasUrl ? serviceUrl(device, service.kind, port).toString()
                                           : address(device) + (portText.isEmpty() ? QString() : QLatin1Char(':') + portText)}};
}

QList<AppLink> appLinksFor(const DeviceService& service, QSettings& settings)
{
    const AppLinks links = readAppLinks(settings);
    const ServiceIdentity identity = identify(service, readScanSetup(settings).services);
    QList<AppLink> found = links.linksFor(identity.key, identity.type);
    if (const AppLink* chosen = links.defaultFor(identity.key, identity.type); chosen != nullptr) {
        const QString key = chosen->key;
        std::stable_partition(found.begin(), found.end(), [&key](const AppLink& link) { return link.key == key; });
    }
    return found;
}

void startAppLink(const AppLink& link, const Device& device, const DeviceService& service, QWidget* parent)
{
    const QHash<QString, QString> values = appValues(device, service);
    bool started = false;
    if (link.associated) {
        // The desktop's own program for the address (the owner, Q202).
        started = QDesktopServices::openUrl(QUrl(values.value(QStringLiteral("url"))));
    } else {
        QStringList command = QStringList{link.program.trimmed()} + fillOptions(link.options, values);
        if (link.inTerminal) {
            command = inTerminal(command);
        }
        started = start(command);
    }
    if (!started) {
        //: %1 is the name of an app link of Settings > Apps
        tell(parent, QCoreApplication::translate("DeviceTools", "\"%1\" could not be started. Check Settings > Apps, or "
                                                                "install the program.")
                         .arg(link.name));
    }
}

void openService(const Device& device, const DeviceService& service, QSettings& settings, QWidget* parent)
{
    if (const QList<AppLink> links = appLinksFor(service, settings); !links.isEmpty()) {
        startAppLink(links.first(), device, service, parent);
        return;
    }
    if (const std::optional<DeviceTool> tool = toolFor(service.kind)) {
        runBuiltIn(*tool, device, parent, service.port);
    }
}

void runTool(DeviceTool tool, const Device& device, QSettings& settings, QWidget* parent, quint16 port)
{
    const DeviceService::Kind kind = kindOf(tool);
    if (kind != DeviceService::Kind::Other) {
        // The device's service of that kind (at the port of its row), else the type's own service.
        DeviceService service{.name = {}, .kind = kind, .port = port};
        if (const ServiceType* own = typeOfKind(kind); own != nullptr) {
            service.name = own->name;
        }
        for (const DeviceService& each : device.services) {
            if (each.kind == kind && (port == 0 || each.port == port)) {
                service = each;
                break;
            }
        }
        if (const QList<AppLink> links = appLinksFor(service, settings); !links.isEmpty()) {
            startAppLink(links.first(), device, service, parent);
            return;
        }
    }
    runBuiltIn(tool, device, parent, port);
}

} // namespace chrono_ip_scanner
