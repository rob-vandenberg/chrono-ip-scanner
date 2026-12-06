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

#pragma once

#include "port_line.h"

#include <QJsonArray>
#include <QList>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// fingerprint.h 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: POST (a page and its body) and SHOW (a value of the reply after the service's name)
// v1.2.85: stepsProblem: what is wrong with the steps alone
// v1.2.73: A fingerprint is a service with a conversation: the steps travel with the service (stepsToJson, stepsFromJson)
// v1.1.69: A fingerprint has a service type: the language its conversation speaks
// v1.1.68: No built-in fingerprints
// v1.1.65: Default ports
// v1.1.60: Initial release

namespace chrono_ip_scanner {

// One step of a fingerprint's conversation (REQUIREMENTS.md, B10.6).
struct FingerprintStep
{
    enum class Command {
        Send,   // sends the text as one line; the line ending is added
        Get,    // asks for a web page ("/status.php"); the program adds the rest of the request
        Post,   // sends a body to a web page ("/sdk <?xml ..."): the page, a space, the body; the rest is added
        Accept, // the last reply must contain the text (any text at all when it is empty)
        Reject, // the last reply must not contain the text
        Show,   // shows the value of the last reply right after the text, up to the next "<", '"', "," or line end
        And,    // starts a group of checks of which all must succeed
        Or,     // starts a group of checks of which one must succeed
        Wait,   // pauses the text's number of seconds, 1 to 60
    };
    Command command = Command::Send;
    QString text{};

    bool operator==(const FingerprintStep&) const = default;
};

// A service's conversation as the scan holds it (REQUIREMENTS.md, B10.6): a fingerprint is a service with a
// conversation (the owner, 3 December 2026, D-016); it matches when every step succeeds, from the first to the last.
struct Fingerprint
{
    QString key{}; // never changes, also when the fingerprint is renamed
    QString name{};
    QList<FingerprintStep> steps{};
    QList<PortLine> ports{}; // the default ports a service of this fingerprint starts with; may be empty
    QString type{};          // the service type its conversation speaks ("smtp", "https"); empty: Generic

    // Why the conversation cannot be held (no name, no check, a wrong step); empty when it can.
    QString problem() const;
    bool operator==(const Fingerprint&) const = default;
};

constexpr int longestWait = 60; // seconds

// The command's word in the editor and in files: "SEND", "GET", "POST", "ACCEPT", "REJECT", "SHOW", "AND", "OR", "WAIT".
QString commandWord(FingerprintStep::Command command);
std::optional<FingerprintStep::Command> commandFromWord(const QString& word);

// Whether the checks of one inspection block (ACCEPT, REJECT, AND and OR lines) all succeed on the reply: AND and OR
// start a group, the block starts as AND, every group must succeed; upper and lower case do not count.
bool inspectionPasses(const QList<FingerprintStep>& block, const QString& reply);

// What a SHOW step finds in the reply: the value right after `before`, up to the next "<", double quote, comma or the
// line's end, without
// spaces at its ends; empty when `before` is not in the reply. Upper and lower case do not count.
QString shownValue(const QString& reply, const QString& before);

// A POST step's text split in the page and the body: "/sdk <?xml ..." gives "/sdk" and "<?xml ...".
struct PostRequest
{
    QString page{};
    QString body{};
};
PostRequest postRequest(const QString& text);

// Why the steps cannot be held (no ACCEPT or REJECT, a wrong step), one short line; empty when they can.
QString stepsProblem(const QList<FingerprintStep>& steps);

// A service's conversation in files: [{"command", "text"}]. `known` is false when a command is not known; that step
// is left out.
QJsonArray stepsToJson(const QList<FingerprintStep>& steps);
QList<FingerprintStep> stepsFromJson(const QJsonArray& json, bool* known = nullptr);

} // namespace chrono_ip_scanner
