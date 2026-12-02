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

#include "fingerprint.h"

#include "port_list.h"

#include <QCoreApplication>
#include <QJsonObject>

#include <algorithm>

// --- Version ------------------------------------------------------------
// fingerprint.cpp 1.1.65

// --- Version history ----------------------------------------------------
// v1.1.65: Default ports, also in JSON
// v1.1.64: 19 predefined fingerprints; Nextcloud no longer takes ownCloud
// v1.1.63: The predefined fingerprints, each from the program's own source or documentation
// v1.1.60: Initial release

namespace chrono_ip_scanner {

namespace {

using Command = FingerprintStep::Command;

const QString typePrefix = QStringLiteral("fingerprint:");

QString tr(const char* text)
{
    return QCoreApplication::translate("Fingerprint", text);
}

struct CommandName
{
    Command command;
    const char* word;
};

constexpr CommandName commandNames[] = {
    {Command::Send, "SEND"}, {Command::Get, "GET"}, {Command::Accept, "ACCEPT"}, {Command::Reject, "REJECT"},
    {Command::And, "AND"},   {Command::Or, "OR"},   {Command::Wait, "WAIT"},
};

bool isCheck(Command command)
{
    return command == Command::Accept || command == Command::Reject;
}

} // namespace

QString Fingerprint::problem() const
{
    if (name.trimmed().isEmpty()) {
        return tr("Give the fingerprint a name.");
    }
    if (std::none_of(steps.cbegin(), steps.cend(), [](const FingerprintStep& step) { return isCheck(step.command); })) {
        return tr("The conversation needs at least one ACCEPT or REJECT, or it never checks anything.");
    }
    for (int at = 0; at < steps.size(); ++at) {
        const FingerprintStep& step = steps.at(at);
        switch (step.command) {
        case Command::Wait: {
            bool number = false;
            const int seconds = step.text.trimmed().toInt(&number);
            if (!number || seconds < 1 || seconds > longestWait) {
                return tr("Step %1: WAIT takes a number of seconds from 1 to %2.").arg(at + 1).arg(longestWait);
            }
            break;
        }
        case Command::Get:
            if (!step.text.trimmed().startsWith(QLatin1Char('/'))) {
                return tr("Step %1: GET takes a page that starts with \"/\", for example /status.php.").arg(at + 1);
            }
            break;
        case Command::Reject:
            if (step.text.isEmpty()) {
                return tr("Step %1: REJECT needs the text that must not be in the reply.").arg(at + 1);
            }
            break;
        case Command::Send:
        case Command::Accept:
        case Command::And:
        case Command::Or:
            break;
        }
    }
    return {};
}

QString commandWord(Command command)
{
    for (const CommandName& each : commandNames) {
        if (each.command == command) {
            return QLatin1String(each.word);
        }
    }
    return {};
}

std::optional<Command> commandFromWord(const QString& word)
{
    for (const CommandName& each : commandNames) {
        if (word.trimmed().compare(QLatin1String(each.word), Qt::CaseInsensitive) == 0) {
            return each.command;
        }
    }
    return std::nullopt;
}

QString fingerprintType(const QString& fingerprintKey)
{
    return typePrefix + fingerprintKey;
}

QString fingerprintOfType(const QString& serviceType)
{
    return serviceType.startsWith(typePrefix) ? serviceType.mid(typePrefix.size()) : QString();
}

bool inspectionPasses(const QList<FingerprintStep>& block, const QString& reply)
{
    Command mode = Command::And;
    bool anyChecked = false;
    bool anyMatched = false;
    bool allMatched = true;
    // An OR group with checks needs one that matched; an AND group needs all; a group without checks asks nothing.
    const auto groupPasses = [&] { return mode == Command::And ? allMatched : !anyChecked || anyMatched; };
    for (const FingerprintStep& step : block) {
        if (step.command == Command::And || step.command == Command::Or) {
            if (!groupPasses()) {
                return false;
            }
            mode = step.command;
            anyChecked = anyMatched = false;
            allMatched = true;
            continue;
        }
        if (!isCheck(step.command)) {
            continue;
        }
        const bool contains = step.text.isEmpty() ? !reply.isEmpty() : reply.contains(step.text, Qt::CaseInsensitive);
        const bool matched = step.command == Command::Accept ? contains : !contains;
        anyChecked = true;
        anyMatched = anyMatched || matched;
        allMatched = allMatched && matched;
    }
    return groupPasses();
}

QList<Fingerprint> predefinedFingerprints()
{
    // Only pages that answer without a login, and texts in the raw answer (no script is run). Each from the
    // program's own source code or documentation, a published detection rule (nuclei-templates, WhatWeb,
    // Wappalyzer), or a real server's answer (2 December 2026). Upper and lower case do not count.
    const auto get = [](const char* page) { return FingerprintStep{.command = Command::Get, .text = QLatin1String(page)}; };
    const auto accept = [](const char* text) {
        return FingerprintStep{.command = Command::Accept, .text = QLatin1String(text)};
    };
    const auto reject = [](const char* text) {
        return FingerprintStep{.command = Command::Reject, .text = QLatin1String(text)};
    };
    const FingerprintStep anyOf{.command = Command::Or, .text = {}};
    const auto fingerprint = [](const char* key, const char* name, QList<FingerprintStep> steps, const char* ports) {
        return Fingerprint{.key = QLatin1String(key), .name = QLatin1String(name), .steps = std::move(steps),
                           .ports = {{.ports = QLatin1String(ports), .protocol = ServiceProtocol::Tcp}}};
    };
    return {
        // cockpit-project/cockpit, src/ws/cockpithandlers.c: /ping answers { "service": "cockpit" }.
        fingerprint("cockpit", "Cockpit", {get("/ping"), accept("\"service\""), accept("cockpit")}, "9090"),
        // nuclei-templates cpanel-login-detect; WHM has a title of its own.
        fingerprint("cpanel", "cPanel", {get("/"), accept("<title>cPanel Login</title>")}, "2083"),
        // A real server: DirectAdmin's own API answers without a login, whatever its skin.
        fingerprint("directadmin", "DirectAdmin",
                    {get("/CMD_API_LOGIN_TEST"), accept("error=1"), accept("text=Not+logged+in")}, "2222"),
        // A real server (4.10): the public info has none of Jellyfin's fields; the web page names Emby's scripts.
        fingerprint("emby", "Emby",
                    {get("/System/Info/Public"), accept("\"ServerName\""), reject("\"StartupWizardCompleted\""),
                     get("/web/index.html"), accept("emby-apiclient")}, "8096, 8920"),
        // grafana.com, HTTP API "Health"; commit and version can be hidden.
        fingerprint("grafana", "Grafana", {get("/api/health"), accept("\"database\"")}, "3000"),
        // home-assistant/frontend, src/html/index.html.template: the title.
        fingerprint("home-assistant", "Home Assistant", {get("/"), accept("<title>Home Assistant</title>")}, "8123"),
        // Two real servers: the version answers without a login, and the start page names Immich.
        fingerprint("immich", "Immich",
                    {get("/api/server/version"), accept("\"major\""), accept("\"prerelease\""), get("/"),
                     accept("Immich")}, "2283"),
        // jellyfin/jellyfin, PublicSystemInfo.cs: fields Emby's answer does not have.
        fingerprint("jellyfin", "Jellyfin",
                    {get("/System/Info/Public"), accept("\"ProductName\""), accept("\"StartupWizardCompleted\"")}, "8096, 8920"),
        // nextcloud/server, status.php: fields older versions have too; ownCloud answers the same page.
        fingerprint("nextcloud", "Nextcloud",
                    {get("/status.php"), accept("\"versionstring\""), accept("\"productname\""),
                     reject("\"productname\":\"ownCloud\"")}, "80, 443"),
        // node-red/node-red, editor-client templates/index.mst with the default title.
        fingerprint("node-red", "Node-RED", {get("/"), accept("<title>Node-RED</title>")}, "1880"),
        // A real server (10.15): status.php names the product, which Nextcloud's does not.
        fingerprint("owncloud", "ownCloud", {get("/status.php"), accept("\"product\":\"ownCloud\"")}, "80, 443"),
        // Plex forum and a security write-up (no Plex documentation): /identity needs no login.
        fingerprint("plex", "Plex", {get("/identity"), accept("<MediaContainer"), accept("machineIdentifier")}, "32400"),
        // nuclei-templates plesk-obsidian-login and plesk-onyx-login.
        fingerprint("plesk", "Plesk",
                    {get("/login_up.php"), anyOf, accept("Plesk Obsidian"), accept("plesk-build"), accept("plesk-root")}, "8443"),
        // nuclei-templates portainer-panel.
        fingerprint("portainer", "Portainer", {get("/"), anyOf, accept("<title>Portainer"), accept("ng-app=\"portainer")}, "9443, 9000"),
        // proxmox/pve-manager, www/index.html.tpl: "<node> - Proxmox Virtual Environment".
        fingerprint("proxmox-ve", "Proxmox VE", {get("/"), accept("Proxmox Virtual Environment")}, "8006"),
        // WhatWeb synology-diskstation and Wappalyzer "Synology DiskStation".
        fingerprint("synology-dsm", "Synology DSM",
                    {get("/"), anyOf, accept("Synology DiskStation"), accept("syno-no-script"),
                     accept("SYNO.SDS.Session")}, "5000, 5001"),
        // nuclei-templates unifi-panel.
        fingerprint("unifi-network", "UniFi Network", {get("/"), accept("<title>UniFi Network</title>")}, "8443"),
        // nuclei-templates webmin-panel; webmin/webmin session_login.cgi (a host name may come first).
        fingerprint("webmin", "Webmin", {get("/"), accept("Login to Webmin")}, "10000"),
        // nuclei-templates whm-login-detect: the same server as cPanel, another title.
        fingerprint("whm", "WHM", {get("/"), accept("<title>WHM Login</title>")}, "2087"),
    };
}

QJsonArray fingerprintsToJson(const QList<Fingerprint>& fingerprints)
{
    QJsonArray list;
    for (const Fingerprint& fingerprint : fingerprints) {
        QJsonArray steps;
        for (const FingerprintStep& step : fingerprint.steps) {
            steps.append(QJsonObject{{QStringLiteral("command"), commandWord(step.command)},
                                     {QStringLiteral("text"), step.text}});
        }
        QJsonArray ports;
        for (const PortLine& line : fingerprint.ports) {
            ports.append(QJsonObject{{QStringLiteral("ports"), line.ports},
                                     {QStringLiteral("protocol"), protocolText(line.protocol)}});
        }
        list.append(QJsonObject{{QStringLiteral("key"), fingerprint.key},
                                {QStringLiteral("name"), fingerprint.name},
                                {QStringLiteral("ports"), ports},
                                {QStringLiteral("steps"), steps}});
    }
    return list;
}

QList<Fingerprint> fingerprintsFromJson(const QJsonArray& json)
{
    QList<Fingerprint> fingerprints;
    for (const QJsonValue& value : json) {
        const QJsonObject object = value.toObject();
        Fingerprint fingerprint{.key = object.value(QStringLiteral("key")).toString(),
                                .name = object.value(QStringLiteral("name")).toString().trimmed(),
                                .steps = {}};
        bool known = true;
        for (const QJsonValue& entry : object.value(QStringLiteral("steps")).toArray()) {
            const QJsonObject step = entry.toObject();
            const std::optional<Command> command = commandFromWord(step.value(QStringLiteral("command")).toString());
            known = known && command.has_value();
            if (command) {
                fingerprint.steps.append({.command = *command, .text = step.value(QStringLiteral("text")).toString()});
            }
        }
        // Default ports came in 1.1.65; a line with a protocol not known, or ports that are not right, is left out.
        for (const QJsonValue& entry : object.value(QStringLiteral("ports")).toArray()) {
            const QJsonObject line = entry.toObject();
            const QString ports = line.value(QStringLiteral("ports")).toString().trimmed();
            const auto protocol = protocolFromText(line.value(QStringLiteral("protocol")).toString());
            if (protocol && readPortList(ports).isValid()) {
                fingerprint.ports.append({.ports = ports, .protocol = *protocol});
            }
        }
        const bool taken = std::any_of(fingerprints.cbegin(), fingerprints.cend(),
                                       [&fingerprint](const Fingerprint& each) { return each.key == fingerprint.key; });
        if (known && !taken && !fingerprint.key.isEmpty() && !fingerprint.name.isEmpty()) {
            fingerprints.append(fingerprint);
        }
    }
    return fingerprints;
}

} // namespace chrono_ip_scanner
