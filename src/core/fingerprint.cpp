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
// fingerprint.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: POST and SHOW; shownValue and postRequest; their step checks
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.85: stepsProblem; "The conversation needs at least one ACCEPT or REJECT." (the owner, 3 December 2026)
// v1.2.73: stepsToJson and stepsFromJson in place of the fingerprints' own lists; no fingerprint service types
// v1.1.69: The service type in JSON
// v1.1.68: No built-in fingerprints
// v1.1.65: Default ports, also in JSON
// v1.1.64: 19 predefined fingerprints; Nextcloud no longer takes ownCloud
// v1.1.63: The predefined fingerprints, each from the program's own source or documentation
// v1.1.60: Initial release

namespace chrono_ip_scanner {

namespace {

using Command = FingerprintStep::Command;


struct CommandName
{
    Command command;
    const char* word;
};

constexpr CommandName commandNames[] = {
    {Command::Send, "SEND"}, {Command::Get, "GET"}, {Command::Post, "POST"}, {Command::Accept, "ACCEPT"},
    {Command::Reject, "REJECT"}, {Command::Show, "SHOW"}, {Command::And, "AND"}, {Command::Or, "OR"},
    {Command::Wait, "WAIT"},
};

bool isCheck(Command command)
{
    return command == Command::Accept || command == Command::Reject;
}

} // namespace

QString Fingerprint::problem() const
{
    if (name.trimmed().isEmpty()) {
        return QCoreApplication::translate("Fingerprint", "Give the fingerprint a name.");
    }
    return stepsProblem(steps);
}

QString stepsProblem(const QList<FingerprintStep>& steps)
{
    if (std::none_of(steps.cbegin(), steps.cend(), [](const FingerprintStep& step) { return isCheck(step.command); })) {
        return QCoreApplication::translate("Fingerprint", "The conversation needs at least one ACCEPT or REJECT.");
    }
    for (int at = 0; at < steps.size(); ++at) {
        const FingerprintStep& step = steps.at(at);
        switch (step.command) {
        case Command::Wait: {
            bool number = false;
            const int seconds = step.text.trimmed().toInt(&number);
            if (!number || seconds < 1 || seconds > longestWait) {
                //: %1 is the step's number, %2 the longest wait in seconds
                return QCoreApplication::translate("Fingerprint",
                                                   "Step %1: WAIT takes a number of seconds from 1 to %2.")
                    .arg(at + 1)
                    .arg(longestWait);
            }
            break;
        }
        case Command::Get:
            if (!step.text.trimmed().startsWith(QLatin1Char('/'))) {
                return QCoreApplication::translate(
                           "Fingerprint", "Step %1: GET takes a page that starts with \"/\", for example /status.php.")
                    .arg(at + 1);
            }
            break;
        case Command::Post: {
            const PostRequest request = postRequest(step.text);
            if (!request.page.startsWith(QLatin1Char('/')) || request.body.isEmpty()) {
                return QCoreApplication::translate(
                           "Fingerprint", "Step %1: POST takes a page that starts with \"/\", then a space and the body.")
                    .arg(at + 1);
            }
            break;
        }
        case Command::Show:
            if (step.text.isEmpty()) {
                return QCoreApplication::translate("Fingerprint",
                                                   "Step %1: SHOW needs the text that stands right before the value.")
                    .arg(at + 1);
            }
            break;
        case Command::Reject:
            if (step.text.isEmpty()) {
                return QCoreApplication::translate("Fingerprint",
                                                   "Step %1: REJECT needs the text that must not be in the reply.")
                    .arg(at + 1);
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

QString shownValue(const QString& reply, const QString& before)
{
    if (before.isEmpty()) {
        return {};
    }
    const qsizetype at = reply.indexOf(before, 0, Qt::CaseInsensitive);
    if (at < 0) {
        return {};
    }
    const qsizetype start = at + before.size();
    qsizetype end = start;
    // It ends where XML, HTML, JSON or a line would end it: "<", a double quote, a comma, a line end.
    static const QString ends = QStringLiteral("<\",\r\n");
    while (end < reply.size() && !ends.contains(reply.at(end))) {
        ++end;
    }
    return reply.mid(start, end - start).trimmed();
}

PostRequest postRequest(const QString& text)
{
    const QString trimmed = text.trimmed();
    const qsizetype space = trimmed.indexOf(QLatin1Char(' '));
    if (space < 0) {
        return {.page = trimmed, .body = {}};
    }
    return {.page = trimmed.left(space), .body = trimmed.mid(space + 1).trimmed()};
}

QJsonArray stepsToJson(const QList<FingerprintStep>& steps)
{
    QJsonArray list;
    for (const FingerprintStep& step : steps) {
        list.append(QJsonObject{{QStringLiteral("command"), commandWord(step.command)}, {QStringLiteral("text"), step.text}});
    }
    return list;
}

QList<FingerprintStep> stepsFromJson(const QJsonArray& json, bool* known)
{
    QList<FingerprintStep> steps;
    for (const QJsonValue& entry : json) {
        const QJsonObject step = entry.toObject();
        const std::optional<Command> command = commandFromWord(step.value(QStringLiteral("command")).toString());
        if (!command) {
            if (known != nullptr) {
                *known = false;
            }
            continue;
        }
        steps.append({.command = *command, .text = step.value(QStringLiteral("text")).toString()});
    }
    return steps;
}

} // namespace chrono_ip_scanner
