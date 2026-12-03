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

#include "settings/service_details.h"

#include "port_list.h"
#include "service_type.h"

#include <QCoreApplication>
#include <QPalette>

#include <algorithm>

// --- Version ------------------------------------------------------------
// service_details.cpp 1.2.80

// --- Version history ----------------------------------------------------
// v1.2.80: "Fingerprint (off)" when it is switched off
// v1.2.73: The conversation of a service with one (D-016)
// v1.1.69: All services a profile like the others
// v1.1.61: A fingerprint's name as Service type
// v1.1.60: The line of a fingerprint
// v1.0.50: Initial release

namespace chrono_ip_scanner::service_details {

namespace {

QString tr(const char* text)
{
    return QCoreApplication::translate("ServiceDetails", text);
}

QString grey(const QString& text, const QPalette& palette)
{
    return QStringLiteral("<span style=\"color:%1\">%2</span>")
        .arg(palette.color(QPalette::PlaceholderText).name(), text);
}

QString heading(const QString& text)
{
    return QStringLiteral("<p style=\"margin-top:10px; margin-bottom:2px\"><b>%1</b></p>").arg(text.toHtmlEscaped());
}

// What the type does, in one line.
QString askLine(ServiceAsk ask)
{
    switch (ask) {
    case ServiceAsk::Connect:
        return tr("Asked whether something answers on the port.");
    case ServiceAsk::Greeting:
        return tr("Reads the first line the server sends.");
    case ServiceAsk::Http:
    case ServiceAsk::Https:
    case ServiceAsk::Upnp:
        return tr("Reads the name the server gives.");
    case ServiceAsk::Dns:
        return tr("Asks a name question.");
    case ServiceAsk::Ntp:
        return tr("Asks the time.");
    case ServiceAsk::Snmp:
        return tr("Asks the device's description.");
    case ServiceAsk::Mdns:
        return tr("Asks which services the device announces.");
    case ServiceAsk::Empty:
        return tr("Sends an empty datagram; shown only when it answers.");
    case ServiceAsk::Fingerprint:
        return tr("When every step succeeds, the service's name shows after its port.");
    }
    return {};
}

} // namespace

QString ofService(const ServiceEntry& service, const ServiceList& list, const QList<ScanProfile>& profiles,
                  const QPalette& palette)
{
    const ServiceGroupEntry* group = list.group(service.group);
    QString text = QStringLiteral("<p style=\"margin:0\"><b>%1</b><br>%2</p>")
                       .arg(service.name.toHtmlEscaped(),
                            grey(group != nullptr ? group->name.toHtmlEscaped() : tr("(No group)"), palette));
    text += heading(tr("Ports"));
    for (const PortLine& line : service.lines) {
        text += QStringLiteral("%1 %2<br>").arg(line.ports.trimmed().toHtmlEscaped(), protocolText(line.protocol));
    }
    text += heading(tr("Service type"));
    text += typeName(service.type).toHtmlEscaped() + QStringLiteral("<br>")
            + grey(askLine(serviceType(service.type).ask), palette);
    // A service with a conversation is a fingerprint (D-016): its conversation, step by step.
    if (!service.steps.isEmpty()) {
        // Off when switched off, and on UDP only, where a conversation cannot run (B10.6).
        const bool tcp = std::any_of(service.lines.cbegin(), service.lines.cend(),
                                     [](const PortLine& line) { return line.protocol != ServiceProtocol::Udp; });
        text += heading(service.fingerprintOn && tcp ? tr("Fingerprint") : tr("Fingerprint (off)"));
        for (const FingerprintStep& step : service.steps) {
            text += QStringLiteral("%1 %2<br>").arg(commandWord(step.command), step.text.toHtmlEscaped());
        }
        text += grey(askLine(ServiceAsk::Fingerprint), palette);
    }
    text += heading(tr("In profiles"));
    QStringList ticking;
    for (const ScanProfile& profile : sortedProfiles(profiles)) {
        if (profile.services.contains(service.key)) {
            ticking.append(QStringLiteral("<a href=\"profile:%1\">%2</a>")
                               .arg(profile.key.toHtmlEscaped(), profile.name.toHtmlEscaped()));
        }
    }
    text += ticking.isEmpty() ? grey(tr("None"), palette) : ticking.join(QStringLiteral("<br>"));
    return text;
}

QString ofGroup(const QString& name, int services, int ticked, const QPalette& palette)
{
    return QStringLiteral("<p style=\"margin:0\"><b>%1</b><br>%2</p>")
        .arg(name.toHtmlEscaped(),
             grey((services == 1 ? tr("1 service") : QCoreApplication::translate("ServiceDetails", "%1 services").arg(services))
                      + QStringLiteral(", ")
                      + QCoreApplication::translate("ServiceDetails", "%1 ticked in this profile").arg(ticked),
                  palette));
}

QString ofResource(const QString& name, const QPalette& palette)
{
    return QStringLiteral("<p style=\"margin:0\"><b>%1</b><br>%2</p>")
        .arg(name.toHtmlEscaped(), grey(tr("A Windows resource: asked of every device that shares files."), palette));
}

QString ofSeveral(int rows, const QPalette& palette)
{
    return grey(QCoreApplication::translate("ServiceDetails", "%1 rows selected").arg(rows), palette);
}

QString ofNothing(const QPalette& palette)
{
    return grey(tr("Choose a service to see its details."), palette);
}

} // namespace chrono_ip_scanner::service_details
