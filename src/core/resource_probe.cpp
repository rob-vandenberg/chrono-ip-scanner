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

// --- Version ------------------------------------------------------------
// resource_probe.cpp 1.0.32

// --- Version history ----------------------------------------------------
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

} // namespace chrono_ip_scanner
