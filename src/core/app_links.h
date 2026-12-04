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

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// app_links.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: Initial release: the app links of Settings > Apps and one default per service (changelist BZ, topic Q195)

class QSettings;

namespace chrono_ip_scanner {

struct ServiceList;

// One app link (B10.5): a program, or the desktop's own program for the address, that opens the services it ticks.
struct AppLink
{
    QString key{};  // never changes; what the defaults point at
    QString name{};
    bool associated = false; // the operating system's associated application opens the service's address
    QString program{};
    QString options{};       // the command-line options, with values such as {ip}
    bool inTerminal = false;
    QStringList services{};  // the keys of the named services it ticks one by one
    QStringList types{};     // the service types it ticks whole: every service of that type, also those added later

    bool operator==(const AppLink& other) const = default;
};

struct AppLinks
{
    QList<AppLink> links{};
    // Per service key, the key of the link a double-click opens (the owner: one default per service, never ambiguous).
    QHash<QString, QString> defaults{};

    bool operator==(const AppLinks& other) const = default;

    const AppLink* link(const QString& key) const;
    // The links that open a service: ticked by its key, or by its type as a whole; sorted by name.
    QList<AppLink> linksFor(const QString& serviceKey, const QString& typeKey) const;
    // The link a double-click on the service opens: the one chosen for it, else the first by name that opens it; null
    // when none does.
    const AppLink* defaultFor(const QString& serviceKey, const QString& typeKey) const;
    // Makes the link the default of the service.
    void setDefault(const QString& serviceKey, const QString& linkKey);
    // The links sorted by name, as the cards stand.
    QList<AppLink> sortedLinks() const;
    // A key no link has.
    QString newKey() const;
};

// Whether a link opens the service.
bool opens(const AppLink& link, const QString& serviceKey, const QString& typeKey);

// The values a command line can hold, without their braces, in the order of the editor's buttons.
const QStringList& appValueNames();

// The service types whose address the desktop opens with its own program: HTTP, HTTPS and FTP.
bool hasAssociatedApplication(const QString& typeKey);

// The four ready-made links: SSH and Telnet in a terminal, FTP and the web with the desktop's own program.
AppLinks readyMadeLinks();

// The links as stored; on the first start the ready-made ones, each taking over the program chosen in the old field
// of Settings > Apps.
AppLinks readAppLinks(QSettings& settings);
void storeAppLinks(QSettings& settings, const AppLinks& links);

// The options split into arguments as a shell would (quotes keep spaces), then every {value} filled in: a value with
// spaces stays one argument; a value not known is empty; a name between braces that is no value stays as written.
QStringList fillOptions(const QString& options, const QHash<QString, QString>& values);

} // namespace chrono_ip_scanner
