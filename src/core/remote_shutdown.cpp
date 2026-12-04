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

#include <algorithm>
#include <string>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winnetwk.h>
#endif

// --- Version ------------------------------------------------------------
// remote_shutdown.cpp 1.2.105

// --- Version history ----------------------------------------------------
// v1.2.105: Windows (D-017): shutdown through Windows' own shutdown.exe, as the named user
// v0.0.10: Initial release

namespace chrono_ip_scanner {

#ifdef Q_OS_WIN

ToolCommand shutdownCommand(const ShutdownRequest& request)
{
    QStringList arguments{request.reboot ? QStringLiteral("/r") : QStringLiteral("/s"), QStringLiteral("/m"),
                          QStringLiteral("\\\\") + request.address, QStringLiteral("/t"),
                          QString::number(std::max(0, request.timeoutSeconds))};
    if (!request.message.isEmpty()) {
        arguments << QStringLiteral("/c") << request.message;
    }
    if (request.forced) {
        arguments << QStringLiteral("/f");
    }
    return {.program = QStringLiteral("shutdown.exe"), .arguments = arguments,
            .environment = QProcessEnvironment::systemEnvironment()};
}

ToolCommand abortShutdownCommand(const QString& address)
{
    return {.program = QStringLiteral("shutdown.exe"),
            .arguments = {QStringLiteral("/a"), QStringLiteral("/m"), QStringLiteral("\\\\") + address},
            .environment = QProcessEnvironment::systemEnvironment()};
}

QString connectAsUser(const ShutdownRequest& request)
{
    if (!request.authenticate || request.user.isEmpty()) {
        return {};
    }
    std::wstring remote = (QStringLiteral("\\\\") + request.address + QStringLiteral("\\IPC$")).toStdWString();
    const std::wstring user = request.user.toStdWString();
    const std::wstring password = request.password.toStdWString();
    NETRESOURCEW resource{};
    resource.dwType = RESOURCETYPE_ANY;
    resource.lpRemoteName = remote.data();
    const DWORD result = ::WNetAddConnection2W(&resource, password.c_str(), user.c_str(), 0);
    // A connection under another account (a mapped drive, say) is refused too: the shutdown must go as the named user.
    if (result == NO_ERROR) {
        return {};
    }
    wchar_t* words = nullptr;
    ::FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
                     result, 0, reinterpret_cast<LPWSTR>(&words), 0, nullptr);
    const QString text = words != nullptr ? QString::fromWCharArray(words).trimmed() : QString::number(result);
    ::LocalFree(words);
    return text;
}

QString toolText(const QByteArray& output)
{
    if (output.isEmpty()) {
        return {};
    }
    const int size = ::MultiByteToWideChar(CP_OEMCP, 0, output.constData(), static_cast<int>(output.size()), nullptr, 0);
    std::wstring wide(static_cast<size_t>(std::max(size, 0)), L'\0');
    ::MultiByteToWideChar(CP_OEMCP, 0, output.constData(), static_cast<int>(output.size()), wide.data(), size);
    return QString::fromStdWString(wide);
}

void disconnectUser(const ShutdownRequest& request)
{
    if (!request.authenticate || request.user.isEmpty()) {
        return;
    }
    const std::wstring remote = (QStringLiteral("\\\\") + request.address + QStringLiteral("\\IPC$")).toStdWString();
    ::WNetCancelConnection2W(remote.c_str(), 0, TRUE);
}

#else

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

QString connectAsUser(const ShutdownRequest&)
{
    return {};
}

QString toolText(const QByteArray& output)
{
    return QString::fromLocal8Bit(output);
}

void disconnectUser(const ShutdownRequest&)
{
}

#endif

} // namespace chrono_ip_scanner
