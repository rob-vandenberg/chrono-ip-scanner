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

#include <QCoreApplication>
#include <QJsonObject>

#include <algorithm>

// --- Version ------------------------------------------------------------
// fingerprint.cpp 1.1.63

// --- Version history ----------------------------------------------------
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
    // Only pages that answer without a login, and texts the program's own source code or documentation puts there
    // (2 December 2026). Upper and lower case do not count.
    const auto get = [](const char* page) { return FingerprintStep{.command = Command::Get, .text = QLatin1String(page)}; };
    const auto accept = [](const char* text) {
        return FingerprintStep{.command = Command::Accept, .text = QLatin1String(text)};
    };
    return {
        // cockpit-project/cockpit, src/ws/cockpithandlers.c: /ping answers { "service": "cockpit" }.
        {.key = QStringLiteral("cockpit"), .name = QStringLiteral("Cockpit"),
         .steps = {get("/ping"), accept("\"service\""), accept("cockpit")}},
        // grafana.com, HTTP API "Health": {"commit": ..., "database": "ok", "version": ...}.
        {.key = QStringLiteral("grafana"), .name = QStringLiteral("Grafana"),
         .steps = {get("/api/health"), accept("\"database\"")}}, // commit and version can be hidden
        // home-assistant/frontend, src/html/index.html.template: the title.
        {.key = QStringLiteral("home-assistant"), .name = QStringLiteral("Home Assistant"),
         .steps = {get("/"), accept("<title>Home Assistant</title>")}},
        // jellyfin/jellyfin, PublicSystemInfo.cs: fields Emby's answer does not have.
        {.key = QStringLiteral("jellyfin"), .name = QStringLiteral("Jellyfin"),
         .steps = {get("/System/Info/Public"), accept("\"ProductName\""), accept("\"StartupWizardCompleted\"")}},
        // nextcloud/server, status.php: fields older versions have too (extendedSupport came later).
        {.key = QStringLiteral("nextcloud"), .name = QStringLiteral("Nextcloud"),
         .steps = {get("/status.php"), accept("\"versionstring\""), accept("\"productname\"")}},
        // node-red/node-red, editor-client templates/index.mst with the default title.
        {.key = QStringLiteral("node-red"), .name = QStringLiteral("Node-RED"),
         .steps = {get("/"), accept("<title>Node-RED</title>")}},
        // proxmox/pve-manager, www/index.html.tpl: "<node> - Proxmox Virtual Environment".
        {.key = QStringLiteral("proxmox-ve"), .name = QStringLiteral("Proxmox VE"),
         .steps = {get("/"), accept("Proxmox Virtual Environment")}},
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
        list.append(QJsonObject{{QStringLiteral("key"), fingerprint.key},
                                {QStringLiteral("name"), fingerprint.name},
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
        const bool taken = std::any_of(fingerprints.cbegin(), fingerprints.cend(),
                                       [&fingerprint](const Fingerprint& each) { return each.key == fingerprint.key; });
        if (known && !taken && !fingerprint.key.isEmpty() && !fingerprint.name.isEmpty()) {
            fingerprints.append(fingerprint);
        }
    }
    return fingerprints;
}

} // namespace chrono_ip_scanner
