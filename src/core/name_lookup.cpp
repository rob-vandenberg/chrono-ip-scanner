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

#include "name_lookup.h"

#include <QHostAddress>
#include <QHostInfo>
#include <QStringDecoder>
#include <QUdpSocket>

// --- Version ------------------------------------------------------------
// name_lookup.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: The names in the charset of Settings > Misc
// v0.0.7: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr quint16 netbiosPort = 137;
constexpr int headerSize = 12;
constexpr int nameEntrySize = 18; // 15 characters, the kind, two flag bytes
constexpr quint8 workstation = 0x00;
constexpr quint8 messenger = 0x03;
constexpr quint8 groupFlag = 0x80;

// A node status request for the name "*": the wildcard, encoded the NetBIOS way (each half byte plus 'A').
QByteArray nodeStatusRequest(quint16 id)
{
    QByteArray request;
    request.append(static_cast<char>(id >> 8)).append(static_cast<char>(id & 0xFF));
    request.append(QByteArray::fromHex("0000" "0001" "0000" "0000" "0000"));
    request.append(char(32));
    QByteArray name(16, '\0');
    name[0] = '*';
    for (const char byte : name) {
        const auto value = static_cast<unsigned char>(byte);
        request.append(static_cast<char>('A' + (value >> 4))).append(static_cast<char>('A' + (value & 0x0F)));
    }
    request.append('\0');
    request.append(QByteArray::fromHex("0021" "0001")); // NBSTAT, class IN
    return request;
}

// The length of an encoded name in an answer, from its first length byte.
int skipName(const QByteArray& data, int at)
{
    while (at < data.size()) {
        const auto length = static_cast<unsigned char>(data.at(at));
        if (length == 0) {
            return at + 1;
        }
        if ((length & 0xC0) == 0xC0) {
            return at + 2;
        }
        at += length + 1;
    }
    return -1;
}

} // namespace

QString dnsName(quint32 address)
{
    const QHostInfo info = QHostInfo::fromName(QHostAddress(address).toString());
    QString name = info.error() == QHostInfo::NoError ? info.hostName() : QString();
    if (name == QHostAddress(address).toString()) {
        return {};
    }
    if (name.endsWith(QLatin1Char('.'))) {
        name.chop(1);
    }
    return name;
}

NetbiosNames readNodeStatus(const QByteArray& answer, const QByteArray& charset)
{
    NetbiosNames names;
    QStringDecoder decoder(charset.constData());
    const auto text = [&decoder](const QByteArray& bytes) {
        return decoder.isValid() ? QString(decoder.decode(bytes)) : QString::fromLatin1(bytes);
    };
    int at = skipName(answer, headerSize);
    // The kind, the class, the time to live and the length of the data.
    at = at < 0 ? -1 : at + 10;
    if (at < 0 || at >= answer.size()) {
        return names;
    }
    const int count = static_cast<unsigned char>(answer.at(at));
    ++at;
    for (int entry = 0; entry < count && at + nameEntrySize <= answer.size(); ++entry, at += nameEntrySize) {
        const QString name = text(answer.mid(at, 15)).trimmed();
        const auto kind = static_cast<quint8>(answer.at(at + 15));
        const bool group = (static_cast<quint8>(answer.at(at + 16)) & groupFlag) != 0;
        if (kind == workstation && !group && names.name.isEmpty()) {
            names.name = name;
        } else if (kind == workstation && group && names.group.isEmpty()) {
            names.group = name;
        } else if (kind == messenger && !group && name.compare(names.name, Qt::CaseInsensitive) != 0
                   && names.user.isEmpty()) {
            // The messenger name that is not the computer's own is the user's.
            names.user = name;
        }
    }
    return names;
}

NetbiosNames netbiosNames(quint32 address, int milliseconds, const QByteArray& charset)
{
    QUdpSocket socket;
    if (!socket.bind(QHostAddress::AnyIPv4, 0)) {
        return {};
    }
    const auto id = static_cast<quint16>(address & 0xFFFF);
    socket.writeDatagram(nodeStatusRequest(id), QHostAddress(address), netbiosPort);
    if (!socket.waitForReadyRead(milliseconds)) {
        return {};
    }
    QByteArray answer(static_cast<int>(socket.pendingDatagramSize()), '\0');
    socket.readDatagram(answer.data(), answer.size());
    return readNodeStatus(answer, charset);
}

} // namespace chrono_ip_scanner
