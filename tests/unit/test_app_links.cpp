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

#include "app_links.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_app_links.cpp 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: Initial release: values, the ready-made links, carrying old programs over, one default per service

using namespace chrono_ip_scanner;

class TestAppLinks : public QObject
{
    Q_OBJECT

private slots:
    void the_values_are_filled_in_after_the_options_are_split();
    void the_four_ready_made_links_do_what_the_program_did();
    void the_first_start_carries_a_chosen_program_over();
    void the_links_and_their_defaults_are_kept();
    void every_service_has_one_default();
};

void TestAppLinks::the_values_are_filled_in_after_the_options_are_split()
{
    const QHash<QString, QString> values = {{QStringLiteral("ip"), QStringLiteral("192.0.2.10")},
                                            {QStringLiteral("port"), QStringLiteral("2222")},
                                            {QStringLiteral("service"), QStringLiteral("My NAS")}};
    QCOMPARE(fillOptions(QStringLiteral("-p {port} {ip}"), values),
             (QStringList{QStringLiteral("-p"), QStringLiteral("2222"), QStringLiteral("192.0.2.10")}));
    // A value with a space stays one argument; quotes keep a typed space; a value not known is empty; a name that is
    // no value stays as written.
    QCOMPARE(fillOptions(QStringLiteral("--title {service} \"a b\" --user={user} {other}"), values),
             (QStringList{QStringLiteral("--title"), QStringLiteral("My NAS"), QStringLiteral("a b"),
                          QStringLiteral("--user="), QStringLiteral("{other}")}));
    QCOMPARE(fillOptions(QStringLiteral("http://{ip}:{port}/"), values), QStringList{QStringLiteral("http://192.0.2.10:2222/")});
}

void TestAppLinks::the_four_ready_made_links_do_what_the_program_did()
{
    const AppLinks made = readyMadeLinks();
    QCOMPARE(made.links.size(), 4);
    const AppLink* ssh = made.link(QStringLiteral("ssh"));
    QVERIFY(ssh != nullptr && ssh->inTerminal && !ssh->associated);
    QCOMPARE(ssh->program, QStringLiteral("ssh"));
    QVERIFY(opens(*ssh, QStringLiteral("anything-of-type-ssh"), QStringLiteral("ssh")));
    QVERIFY(made.link(QStringLiteral("telnet"))->inTerminal);
    QVERIFY(made.link(QStringLiteral("ftp"))->associated);
    const AppLink* web = made.link(QStringLiteral("web"));
    QVERIFY(web->associated);
    QVERIFY(opens(*web, {}, QStringLiteral("http")) && opens(*web, {}, QStringLiteral("https")));
    QVERIFY(!opens(*web, {}, QStringLiteral("ftp")));
}

void TestAppLinks::the_first_start_carries_a_chosen_program_over()
{
    QTemporaryDir folder;
    QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    settings.setValue(QStringLiteral("misc/ssh"), QStringLiteral("/usr/bin/putty"));
    settings.setValue(QStringLiteral("misc/http"), QStringLiteral("/usr/bin/firefox"));
    const AppLinks links = readAppLinks(settings);
    const AppLink* ssh = links.link(QStringLiteral("ssh"));
    QCOMPARE(ssh->program, QStringLiteral("/usr/bin/putty"));
    QCOMPARE(ssh->options, QStringLiteral("{ip}"));
    QVERIFY(!ssh->inTerminal);
    const AppLink* web = links.link(QStringLiteral("web"));
    QVERIFY(!web->associated);
    QCOMPARE(web->program, QStringLiteral("/usr/bin/firefox"));
    QCOMPARE(web->options, QStringLiteral("{url}"));
    // Not chosen: as ready-made.
    QVERIFY(links.link(QStringLiteral("ftp"))->associated);
    QVERIFY(links.link(QStringLiteral("telnet"))->inTerminal);
}

void TestAppLinks::the_links_and_their_defaults_are_kept()
{
    QTemporaryDir folder;
    QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    AppLinks links = readyMadeLinks();
    links.links.append({.key = QStringLiteral("link-1"), .name = QStringLiteral("My tool"), .associated = false,
                        .program = QStringLiteral("mytool"), .options = QStringLiteral("--host {ip}"),
                        .inTerminal = false, .services = {QStringLiteral("own-62772")}, .types = {}});
    links.setDefault(QStringLiteral("own-62772"), QStringLiteral("link-1"));
    links.setDefault(QStringLiteral("gone-service"), QStringLiteral("gone-link"));
    storeAppLinks(settings, links);
    const AppLinks kept = readAppLinks(settings);
    QCOMPARE(kept.links, links.links);
    QCOMPARE(kept.defaults.value(QStringLiteral("own-62772")), QStringLiteral("link-1"));
    // A default whose link is gone is not kept.
    QVERIFY(!kept.defaults.contains(QStringLiteral("gone-service")));
}

void TestAppLinks::every_service_has_one_default()
{
    AppLinks links;
    links.links = {{.key = QStringLiteral("b"), .name = QStringLiteral("Beta"), .associated = false,
                    .program = QStringLiteral("b"), .options = {}, .inTerminal = false,
                    .services = {QStringLiteral("own")}, .types = {}},
                   {.key = QStringLiteral("a"), .name = QStringLiteral("Alpha"), .associated = false,
                    .program = QStringLiteral("a"), .options = {}, .inTerminal = false, .services = {},
                    .types = {QStringLiteral("generic")}}};
    // Nothing chosen: the first by name that opens it.
    QCOMPARE(links.defaultFor(QStringLiteral("own"), QStringLiteral("generic"))->key, QStringLiteral("a"));
    links.setDefault(QStringLiteral("own"), QStringLiteral("b"));
    QCOMPARE(links.defaultFor(QStringLiteral("own"), QStringLiteral("generic"))->key, QStringLiteral("b"));
    QCOMPARE(links.linksFor(QStringLiteral("own"), QStringLiteral("generic")).size(), 2);
    // The chosen link no longer opens it: the other one is its default.
    links.links[0].services.clear();
    QCOMPARE(links.defaultFor(QStringLiteral("own"), QStringLiteral("generic"))->key, QStringLiteral("a"));
    // No link opens it: no default.
    QVERIFY(links.defaultFor(QStringLiteral("own"), QStringLiteral("ssh")) == nullptr);
}

QTEST_GUILESS_MAIN(TestAppLinks)
#include "test_app_links.moc"
