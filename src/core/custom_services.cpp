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

#include "custom_services.h"

#include "port_list.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

// --- Version ------------------------------------------------------------
// custom_services.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int fileFormat = 1;
const QString programName = QStringLiteral("Chrono IP Scanner");
const QString listKey = QStringLiteral("custom-services/list");

QString tr(const char* text)
{
    return QCoreApplication::translate("CustomServices", text);
}

} // namespace

QString CustomService::problem() const
{
    if (name.trimmed().isEmpty()) {
        return tr("Give the service a name.");
    }
    for (const CustomPortLine& line : lines) {
        if (const PortList list = readPortList(line.ports); !list.isValid()) {
            return list.error;
        }
    }
    if (lines.isEmpty()) {
        return tr("Give the service one or more ports.");
    }
    return {};
}

quint16 CustomService::lowestPort() const
{
    quint16 low = 0;
    for (const CustomPortLine& line : lines) {
        const quint16 port = readPortList(line.ports).lowest();
        if (port != 0 && (low == 0 || port < low)) {
            low = port;
        }
    }
    return low;
}

QString protocolName(ServiceProtocol protocol)
{
    switch (protocol) {
    case ServiceProtocol::Tcp:
        break;
    case ServiceProtocol::Udp:
        return QStringLiteral("UDP");
    case ServiceProtocol::TcpAndUdp:
        return QStringLiteral("TCP+UDP");
    }
    return QStringLiteral("TCP");
}

std::optional<ServiceProtocol> protocolFromName(const QString& name)
{
    for (const ServiceProtocol protocol : {ServiceProtocol::Tcp, ServiceProtocol::Udp, ServiceProtocol::TcpAndUdp}) {
        if (name.compare(protocolName(protocol), Qt::CaseInsensitive) == 0) {
            return protocol;
        }
    }
    return std::nullopt;
}

QByteArray customServicesToJson(const QList<CustomService>& services)
{
    QJsonArray list;
    for (const CustomService& service : services) {
        QJsonArray lines;
        for (const CustomPortLine& line : service.lines) {
            lines.append(QJsonObject{{QStringLiteral("ports"), line.ports},
                                     {QStringLiteral("protocol"), protocolName(line.protocol)}});
        }
        list.append(QJsonObject{{QStringLiteral("name"), service.name},
                                {QStringLiteral("group"), service.group},
                                {QStringLiteral("on"), service.on},
                                {QStringLiteral("ports"), lines}});
    }
    const QJsonObject file{{QStringLiteral("program"), programName},
                           {QStringLiteral("format"), fileFormat},
                           {QStringLiteral("services"), list}};
    return QJsonDocument(file).toJson(QJsonDocument::Indented);
}

std::optional<QList<CustomService>> customServicesFromJson(const QByteArray& json, QString* why)
{
    const auto fail = [why](const QString& reason) {
        if (why != nullptr) {
            *why = reason;
        }
        return std::nullopt;
    };
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return fail(tr("The file is not a list of services: it is not a JSON file, or it is damaged."));
    }
    const QJsonObject file = document.object();
    if (file.value(QStringLiteral("program")).toString() != programName
        || !file.value(QStringLiteral("services")).isArray()) {
        return fail(tr("The file is not a list of services exported by Chrono IP Scanner."));
    }
    if (file.value(QStringLiteral("format")).toInt() != fileFormat) {
        return fail(tr("The file was made by another version of Chrono IP Scanner, in a form this version cannot "
                       "read."));
    }
    QList<CustomService> services;
    const QJsonArray list = file.value(QStringLiteral("services")).toArray();
    for (const QJsonValue& value : list) {
        const QJsonObject object = value.toObject();
        CustomService service;
        service.name = object.value(QStringLiteral("name")).toString().trimmed();
        service.group = object.value(QStringLiteral("group")).toString().trimmed();
        service.on = object.value(QStringLiteral("on")).toBool(true);
        if (service.name.isEmpty()) {
            return fail(tr("Service %1 in the file has no name.").arg(services.size() + 1));
        }
        for (const QJsonValue& entry : object.value(QStringLiteral("ports")).toArray()) {
            const QJsonObject line = entry.toObject();
            const std::optional<ServiceProtocol> protocol =
                protocolFromName(line.value(QStringLiteral("protocol")).toString());
            if (!protocol) {
                return fail(tr("The service \"%1\" in the file has a protocol that is not TCP, UDP or TCP+UDP.")
                                .arg(service.name));
            }
            service.lines.append({.ports = line.value(QStringLiteral("ports")).toString().trimmed(),
                                  .protocol = *protocol});
        }
        if (const QString problem = service.problem(); !problem.isEmpty()) {
            return fail(tr("The service \"%1\" in the file is not right: %2").arg(service.name, problem));
        }
        services.append(service);
    }
    return services;
}

QList<CustomService> addCustomServices(const QList<CustomService>& mine, const QList<CustomService>& added)
{
    QList<CustomService> result = mine;
    for (const CustomService& service : added) {
        const auto same = std::find_if(result.begin(), result.end(), [&service](const CustomService& own) {
            return own.name.trimmed().compare(service.name.trimmed(), Qt::CaseInsensitive) == 0;
        });
        if (same != result.end()) {
            *same = service;
        } else {
            result.append(service);
        }
    }
    return result;
}

QList<CustomService> readCustomServices(const QSettings& settings)
{
    const QByteArray json = settings.value(listKey).toByteArray();
    if (json.isEmpty()) {
        return {};
    }
    // The settings file keeps every service as it was typed, ports that are not right yet included.
    QList<CustomService> services;
    const QJsonArray list = QJsonDocument::fromJson(json).object().value(QStringLiteral("services")).toArray();
    for (const QJsonValue& value : list) {
        const QJsonObject object = value.toObject();
        CustomService service{.name = object.value(QStringLiteral("name")).toString(),
                              .group = object.value(QStringLiteral("group")).toString(),
                              .on = object.value(QStringLiteral("on")).toBool(true),
                              .lines = {}};
        for (const QJsonValue& entry : object.value(QStringLiteral("ports")).toArray()) {
            const QJsonObject line = entry.toObject();
            service.lines.append(
                {.ports = line.value(QStringLiteral("ports")).toString(),
                 .protocol = protocolFromName(line.value(QStringLiteral("protocol")).toString()).value_or(ServiceProtocol::Tcp)});
        }
        services.append(service);
    }
    return services;
}

void writeCustomServices(QSettings& settings, const QList<CustomService>& services)
{
    if (services.isEmpty()) {
        settings.remove(listKey);
        return;
    }
    settings.setValue(listKey, QString::fromUtf8(customServicesToJson(services)));
}

} // namespace chrono_ip_scanner
