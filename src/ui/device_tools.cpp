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

#include "settings/section_scanning.h"
#include "wake_on_lan.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QFileInfo>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

// --- Version ------------------------------------------------------------
// device_tools.cpp 1.3.113

// --- Version history ----------------------------------------------------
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
    QMessageBox::information(parent, QStringLiteral("Chrono IP Scanner"), text);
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

// The program the person chose in Settings > Apps, with the address as its argument; the default otherwise.
bool startChosen(QSettings& settings, const QString& key, const QString& address, const QStringList& fallback)
{
    const QString chosen = settings.value(key).toString().trimmed();
    if (!chosen.isEmpty()) {
        return start({chosen, address});
    }
    return start(fallback);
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

void runTool(DeviceTool tool, const Device& device, QSettings& settings, QWidget* parent, quint16 port)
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
        started = startChosen(settings, scan_settings::telnetProgram, ip,
                              inTerminal(port != 0 && port != 23 ? QStringList{QStringLiteral("telnet"), ip, QString::number(port)}
                                                                 : QStringList{QStringLiteral("telnet"), ip}));
        break;
    case DeviceTool::Ssh:
        started = startChosen(settings, scan_settings::sshProgram, ip,
                              inTerminal(port != 0 && port != 22
                                             ? QStringList{QStringLiteral("ssh"), QStringLiteral("-p"), QString::number(port), ip}
                                             : QStringList{QStringLiteral("ssh"), ip}));
        break;
    case DeviceTool::Http:
    case DeviceTool::Https:
    case DeviceTool::Ftp: {
        const DeviceService::Kind kind = tool == DeviceTool::Https ? DeviceService::Kind::Https
                                         : tool == DeviceTool::Ftp ? DeviceService::Kind::Ftp
                                                                   : DeviceService::Kind::Http;
        const QString url = serviceUrl(device, kind, port).toString();
        const QString key = tool == DeviceTool::Ftp ? scan_settings::ftpProgram : scan_settings::httpProgram;
        if (!settings.value(key).toString().trimmed().isEmpty()) {
            started = start({settings.value(key).toString().trimmed(), url});
        } else {
            started = QDesktopServices::openUrl(QUrl(url));
        }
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

} // namespace chrono_ip_scanner
