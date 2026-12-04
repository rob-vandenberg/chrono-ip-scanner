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

#include "resource_probe.h"

#include <QElapsedTimer>
#include <QHostAddress>
#include <QProcess>
#include <QSslSocket>
#include <QTcpSocket>

#ifdef Q_OS_WIN
#include <QDateTime>
#include <QTimeZone>

#include <chrono>
#include <future>
#include <memory>
#include <thread>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <lm.h>
#endif

// --- Version ------------------------------------------------------------
// resource_probe.cpp 1.2.105

// --- Version history ----------------------------------------------------
// v1.2.105: Windows (D-017): the shares and the date through Windows itself
// v1.0.32: The web check takes its port; FTP and RDP are asked by the service probe
// v0.0.7: Initial release

namespace chrono_ip_scanner {

namespace {

// Reads until the end of the headers, the connection's end, or the time.
QByteArray readHeaders(QTcpSocket& socket, int milliseconds)
{
    QByteArray response;
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < milliseconds && !response.contains("\r\n\r\n") && response.size() < 16384) {
        if (!socket.waitForReadyRead(static_cast<int>(milliseconds - clock.elapsed()))) {
            break;
        }
        response.append(socket.readAll());
    }
    return response;
}

#ifndef Q_OS_WIN
// Runs a tool, returns what it wrote; nothing when it is missing, fails or takes too long.
QByteArray run(const QString& program, const QStringList& arguments, int milliseconds)
{
    QProcess process;
    process.start(program, arguments);
    if (!process.waitForStarted(milliseconds)) {
        return {};
    }
    process.closeWriteChannel();
    if (!process.waitForFinished(milliseconds)) {
        process.kill();
        process.waitForFinished(1000);
        return {};
    }
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0 ? process.readAllStandardOutput()
                                                                                    : QByteArray();
}
#endif

} // namespace

QString serverHeader(const QByteArray& response)
{
    for (const QByteArray& line : response.split('\n')) {
        if (line.toLower().startsWith("server:")) {
            return QString::fromLatin1(line.mid(7)).trimmed();
        }
    }
    return {};
}

QString ftpGreeting(const QByteArray& greeting)
{
    const QByteArray line = greeting.split('\n').value(0).trimmed();
    if (!line.startsWith("220")) {
        return {};
    }
    // "220-" starts a greeting of more lines; only that one dash goes.
    QByteArray text = line.mid(3);
    if (text.startsWith('-')) {
        text.remove(0, 1);
    }
    return QString::fromLatin1(text).trimmed();
}

QList<DeviceShare> readShareList(const QByteArray& output)
{
    // smbclient -g writes one share per line: "Disk|Name|Comment" or "Printer|Name|Comment".
    QList<DeviceShare> shares;
    for (const QByteArray& line : output.split('\n')) {
        const QList<QByteArray> parts = line.trimmed().split('|');
        if (parts.size() < 2 || (parts.at(0) != "Disk" && parts.at(0) != "Printer")) {
            continue;
        }
        const QString name = QString::fromUtf8(parts.at(1));
        // Administrative shares, which end in "$", are not for people.
        if (name.isEmpty() || name.endsWith(QLatin1Char('$'))) {
            continue;
        }
        shares.append({.name = name,
                       .isPrinter = parts.at(0) == "Printer",
                       .remark = parts.size() > 2 ? QString::fromUtf8(parts.at(2)) : QString()});
    }
    return shares;
}

std::optional<DeviceService> webService(quint32 address, quint16 port, bool secure, int milliseconds)
{
    QSslSocket socket;
    // Only the server's name is read: a certificate nobody vouches for does not keep it from saying it.
    socket.setPeerVerifyMode(QSslSocket::VerifyNone);
    if (secure) {
        socket.connectToHostEncrypted(QHostAddress(address).toString(), port);
        if (!socket.waitForEncrypted(milliseconds)) {
            return std::nullopt;
        }
    } else {
        socket.connectToHost(QHostAddress(address), port);
        if (!socket.waitForConnected(milliseconds)) {
            return std::nullopt;
        }
    }
    socket.write("HEAD / HTTP/1.0\r\nHost: " + QHostAddress(address).toString().toLatin1()
                 + "\r\nUser-Agent: Chrono-IP-Scanner\r\nConnection: close\r\n\r\n");
    socket.waitForBytesWritten(milliseconds);
    const QByteArray response = readHeaders(socket, milliseconds);
    socket.abort();
    return DeviceService{.name = secure ? QStringLiteral("HTTPS") : QStringLiteral("HTTP"),
                         .kind = secure ? DeviceService::Kind::Https : DeviceService::Kind::Http,
                         .port = port,
                         .protocol = DeviceService::Protocol::Tcp,
                         .banner = serverHeader(response)};
}

#ifdef Q_OS_WIN

namespace {

// Windows' own calls for a device's shares and date wait as long as the network makes them; the scan waits at most
// `milliseconds` and leaves a late answer to finish on its own.
template <typename Result, typename Ask>
Result withinTime(int milliseconds, Ask ask)
{
    auto promise = std::make_shared<std::promise<Result>>();
    std::future<Result> answer = promise->get_future();
    std::thread([promise, ask] { promise->set_value(ask()); }).detach();
    if (answer.wait_for(std::chrono::milliseconds(std::max(milliseconds, 1))) != std::future_status::ready) {
        return {};
    }
    return answer.get();
}

std::wstring serverName(quint32 address)
{
    return (QStringLiteral("\\\\") + QHostAddress(address).toString()).toStdWString();
}

} // namespace

// Windows (D-017): the shares through Windows itself, as the logged-in person; no Samba tools needed.
QList<DeviceShare> sharesOf(quint32 address, int milliseconds)
{
    const std::wstring server = serverName(address);
    return withinTime<QList<DeviceShare>>(milliseconds, [server] {
        QList<DeviceShare> shares;
        SHARE_INFO_1* list = nullptr;
        DWORD read = 0;
        DWORD total = 0;
        const NET_API_STATUS status = ::NetShareEnum(const_cast<LPWSTR>(server.c_str()), 1,
                                                     reinterpret_cast<LPBYTE*>(&list), MAX_PREFERRED_LENGTH, &read,
                                                     &total, nullptr);
        if ((status == NERR_Success || status == ERROR_MORE_DATA) && list != nullptr) {
            for (DWORD at = 0; at < read; ++at) {
                const DWORD kind = list[at].shi1_type & ~static_cast<DWORD>(STYPE_SPECIAL);
                const QString name = QString::fromWCharArray(list[at].shi1_netname);
                // As on Linux: folders and printers, never the administrative shares that end in "$".
                if ((kind != STYPE_DISKTREE && kind != STYPE_PRINTQ) || name.isEmpty() || name.endsWith(QLatin1Char('$'))) {
                    continue;
                }
                shares.append({.name = name,
                               .isPrinter = kind == STYPE_PRINTQ,
                               .remark = QString::fromWCharArray(list[at].shi1_remark)});
            }
        }
        if (list != nullptr) {
            ::NetApiBufferFree(list);
        }
        return shares;
    });
}

QString dateOf(quint32 address, int milliseconds)
{
    const std::wstring server = serverName(address);
    return withinTime<QString>(milliseconds, [server] {
        TIME_OF_DAY_INFO* day = nullptr;
        QString text;
        if (::NetRemoteTOD(server.c_str(), reinterpret_cast<LPBYTE*>(&day)) == NERR_Success && day != nullptr) {
            const QDateTime utc(QDate(static_cast<int>(day->tod_year), static_cast<int>(day->tod_month),
                                      static_cast<int>(day->tod_day)),
                                QTime(static_cast<int>(day->tod_hours), static_cast<int>(day->tod_mins),
                                      static_cast<int>(day->tod_secs)),
                                QTimeZone::UTC);
            // The device's own time: its zone is given in minutes west of UTC, -1 when it does not say.
            const int west = day->tod_timezone == -1 ? 0 : static_cast<int>(day->tod_timezone);
            text = utc.addSecs(-60LL * west).toString(QStringLiteral("ddd MMM d HH:mm:ss yyyy"));
        }
        if (day != nullptr) {
            ::NetApiBufferFree(day);
        }
        return text;
    });
}

#else

QList<DeviceShare> sharesOf(quint32 address, int milliseconds)
{
    const QString host = QHostAddress(address).toString();
    return readShareList(run(QStringLiteral("smbclient"),
                             {QStringLiteral("-N"), QStringLiteral("-g"), QStringLiteral("-L"),
                              QStringLiteral("//") + host},
                             milliseconds));
}

QString dateOf(quint32 address, int milliseconds)
{
    const QByteArray output = run(QStringLiteral("net"),
                                  {QStringLiteral("time"), QStringLiteral("-S"), QHostAddress(address).toString()},
                                  milliseconds);
    return QString::fromLocal8Bit(output).trimmed();
}

#endif

} // namespace chrono_ip_scanner
