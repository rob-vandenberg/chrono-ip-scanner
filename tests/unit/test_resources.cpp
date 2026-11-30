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
#include "resource_probe.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_resources.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: The NetBIOS charset
// v0.0.7: Initial release

using namespace chrono_ip_scanner;

namespace {

// One name entry of a node status answer: 15 characters, its kind, two flag bytes.
QByteArray entry(const char* name, quint8 kind, bool group)
{
    QByteArray made = QByteArray(name).leftJustified(15, ' ');
    made.append(static_cast<char>(kind));
    made.append(static_cast<char>(group ? 0x84 : 0x04)).append('\0');
    return made;
}

} // namespace

class TestResources : public QObject
{
    Q_OBJECT

private slots:
    void a_node_status_answer_gives_the_name_the_group_and_the_user()
    {
        QByteArray answer = QByteArray::fromHex("1234" "8400" "0000" "0001" "0000" "0000");
        answer.append(char(32)).append(QByteArray(32, 'A')).append('\0');
        answer.append(QByteArray::fromHex("0021" "0001" "00000000" "0041"));
        answer.append(char(4));
        answer.append(entry("OFFICE-PC", 0x00, false));
        answer.append(entry("WORKGROUP", 0x00, true));
        answer.append(entry("OFFICE-PC", 0x03, false));
        answer.append(entry("ALICE", 0x03, false));
        const NetbiosNames names = readNodeStatus(answer);
        QCOMPARE(names.name, QStringLiteral("OFFICE-PC"));
        QCOMPARE(names.group, QStringLiteral("WORKGROUP"));
        QCOMPARE(names.user, QStringLiteral("ALICE"));
    }

    void the_names_are_read_in_the_chosen_charset()
    {
        QByteArray answer = QByteArray::fromHex("1234" "8400" "0000" "0001" "0000" "0000");
        answer.append(char(32)).append(QByteArray(32, 'A')).append('\0');
        answer.append(QByteArray::fromHex("0021" "0001" "00000000" "0013"));
        answer.append(char(1));
        // "PC" followed by the Cyrillic letter Zhe in windows-1251.
        answer.append(entry("PC\xC6", 0x00, false));
        QCOMPARE(readNodeStatus(answer, "windows-1251").name, QStringLiteral("PC") + QChar(0x0416));
        QCOMPARE(readNodeStatus(answer, "windows-1252").name, QStringLiteral("PC") + QChar(0x00C6));
    }

    void a_broken_answer_gives_nothing()
    {
        QCOMPARE(readNodeStatus(QByteArray("short")).name, QString());
        QCOMPARE(readNodeStatus(QByteArray()).group, QString());
    }

    void the_server_header_names_the_web_server()
    {
        QCOMPARE(serverHeader("HTTP/1.1 200 OK\r\nDate: x\r\nServer: Apache/2\r\n\r\n"), QStringLiteral("Apache/2"));
        QCOMPARE(serverHeader("HTTP/1.1 200 OK\r\nserver:  nginx \r\n\r\n"), QStringLiteral("nginx"));
        QCOMPARE(serverHeader("HTTP/1.1 200 OK\r\n\r\n"), QString());
    }

    void the_ftp_greeting_loses_its_number()
    {
        QCOMPARE(ftpGreeting("220 Pure-FTPd\r\n"), QStringLiteral("Pure-FTPd"));
        QCOMPARE(ftpGreeting("220-Welcome\r\n220 more\r\n"), QStringLiteral("Welcome"));
        QCOMPARE(ftpGreeting("421 busy\r\n"), QString());
    }

    void the_share_list_keeps_folders_and_printers_for_people()
    {
        const QList<DeviceShare> shares = readShareList("Disk|Pictures|Photos\nDisk|IPC$|IPC Service\n"
                                                        "Printer|Office|Second floor\nWorkgroup|HOME|SERVER\n");
        QCOMPARE(shares.size(), 2);
        QCOMPARE(shares.at(0).name, QStringLiteral("Pictures"));
        QVERIFY(!shares.at(0).isPrinter);
        QCOMPARE(shares.at(0).remark, QStringLiteral("Photos"));
        QCOMPARE(shares.at(1).name, QStringLiteral("Office"));
        QVERIFY(shares.at(1).isPrinter);
    }
};

QTEST_GUILESS_MAIN(TestResources)
#include "test_resources.moc"
