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

#include "device_export.h"

#include <QCoreApplication>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

// --- Version ------------------------------------------------------------
// device_export.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: A service's shown value (SHOW) is kept in the file
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.74: A service keeps the conversation that did not match
// v1.2.97: ports-asked="yes"/"no" on a device; a file without it: asked when the device has rows
// v1.1.69: A service keeps the fingerprint that recognized it
// v1.0.32: Services with a name, a port and a protocol; CSV carries them in a column of their own
// v0.0.11: Initial release

namespace chrono_ip_scanner {

namespace {

QString statusText(DeviceStatus status)
{
    switch (status) {
    case DeviceStatus::Alive:
        return QCoreApplication::translate("DeviceExport", "On");
    case DeviceStatus::Dead:
        return QCoreApplication::translate("DeviceExport", "Off");
    case DeviceStatus::Unknown:
        break;
    }
    return QCoreApplication::translate("DeviceExport", "Unknown");
}

QString statusKey(DeviceStatus status)
{
    return status == DeviceStatus::Alive ? QStringLiteral("alive")
           : status == DeviceStatus::Dead ? QStringLiteral("dead")
                                          : QStringLiteral("unknown");
}

DeviceStatus statusFromKey(QStringView key)
{
    return key == QLatin1String("alive")  ? DeviceStatus::Alive
           : key == QLatin1String("dead") ? DeviceStatus::Dead
                                          : DeviceStatus::Unknown;
}

DeviceService::Kind kindFromName(QStringView name)
{
    for (const DeviceService::Kind kind :
         {DeviceService::Kind::Http, DeviceService::Kind::Https, DeviceService::Kind::Ftp, DeviceService::Kind::Ssh,
          DeviceService::Kind::Telnet, DeviceService::Kind::Rdp}) {
        if (name == serviceKindName(kind)) {
            return kind;
        }
    }
    return DeviceService::Kind::Other;
}

// "SMTP (25), ESMTP Postfix; HTTP (80)".
QString servicesText(const Device& device)
{
    QStringList texts;
    for (const DeviceService& service : device.services) {
        texts.append(serviceText(service));
    }
    return texts.join(QStringLiteral("; "));
}

// A CSV field in quotes where it holds the separator, a quote or a line break.
QString csvField(const QString& text, QChar separator)
{
    if (!text.contains(separator) && !text.contains(QLatin1Char('"')) && !text.contains(QLatin1Char('\n'))) {
        return text;
    }
    QString quoted = text;
    quoted.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + quoted + QLatin1Char('"');
}

} // namespace

QList<ExportColumn> exportColumns(const QStringList& shown)
{
    const QList<ExportColumn> all = {
        {QCoreApplication::translate("DeviceExport", "Status"), [](const Device& d) { return statusText(d.status); }},
        {QCoreApplication::translate("DeviceExport", "Name"), [](const Device& d) { return shownName(d); }},
        {QCoreApplication::translate("DeviceExport", "IP"), [](const Device& d) { return d.address.toString(); }},
        {QCoreApplication::translate("DeviceExport", "NetBIOS group"), [](const Device& d) { return d.netbiosGroup; }},
        {QCoreApplication::translate("DeviceExport", "Manufacturer"), [](const Device& d) { return d.manufacturer; }},
        {QCoreApplication::translate("DeviceExport", "MAC address"), [](const Device& d) { return d.mac; }},
        {QCoreApplication::translate("DeviceExport", "User"), [](const Device& d) { return d.user; }},
        {QCoreApplication::translate("DeviceExport", "Date"), [](const Device& d) { return d.date; }},
        {QCoreApplication::translate("DeviceExport", "Comments"), [](const Device& d) { return d.comment; }},
    };
    if (shown.isEmpty()) {
        return all;
    }
    QList<ExportColumn> picked;
    for (const ExportColumn& column : all) {
        if (shown.contains(column.heading)) {
            picked.append(column);
        }
    }
    return picked;
}

QString toHtml(const QList<Device>& devices, const QList<ExportColumn>& columns, const QString& title)
{
    QString html = QStringLiteral("<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>%1</title>"
                                  "<style>table{border-collapse:collapse}th,td{border:1px solid #888;padding:3px 6px;"
                                  "vertical-align:top}th{background:#eee}td.detail{padding-left:24px}</style>"
                                  "</head><body>\n<table>\n<tr>")
                       .arg(title.toHtmlEscaped());
    for (const ExportColumn& column : columns) {
        html += QStringLiteral("<th>%1</th>").arg(column.heading.toHtmlEscaped());
    }
    html += QStringLiteral("</tr>\n");
    const int span = static_cast<int>(columns.size()) - 1;
    for (const Device& device : devices) {
        html += QStringLiteral("<tr>");
        for (const ExportColumn& column : columns) {
            html += QStringLiteral("<td>%1</td>").arg(column.text(device).toHtmlEscaped());
        }
        html += QStringLiteral("</tr>\n");
        // Under the device its services and shares, from the second column across the row.
        const auto detail = [&](const QString& heading, const QString& text) {
            html += QStringLiteral("<tr><td></td><td class=\"detail\" colspan=\"%1\">%2:<br>&nbsp;&nbsp;&nbsp;&nbsp;%3</td></tr>\n")
                        .arg(span)
                        .arg(heading.toHtmlEscaped(), text.toHtmlEscaped());
        };
        for (const DeviceService& service : device.services) {
            detail(serviceHeading(service), service.banner);
        }
        for (const DeviceShare& share : device.shares) {
            detail(share.isPrinter ? QCoreApplication::translate("DeviceExport", "Printer")
                                   : QCoreApplication::translate("DeviceExport", "Shared folder"),
                   share.name);
        }
    }
    return html + QStringLiteral("</table>\n</body></html>\n");
}

QByteArray toXml(const QList<Device>& devices)
{
    QByteArray xml;
    QXmlStreamWriter writer(&xml);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("devices"));
    for (const Device& device : devices) {
        writer.writeStartElement(QStringLiteral("device"));
        writer.writeAttribute(QStringLiteral("ip"), device.address.toString());
        writer.writeAttribute(QStringLiteral("status"), statusKey(device.status));
        // Silent or not asked (Quick) stays so after reading the file back (the owner, 4 December 2026).
        writer.writeAttribute(QStringLiteral("ports-asked"), device.portsAsked ? QStringLiteral("yes") : QStringLiteral("no"));
        const std::pair<const char*, const QString*> fields[] = {
            {"name", &device.name},       {"given-name", &device.givenName}, {"mac", &device.mac},
            {"manufacturer", &device.manufacturer}, {"netbios-group", &device.netbiosGroup}, {"user", &device.user},
            {"date", &device.date},       {"comment", &device.comment}};
        for (const auto& [name, value] : fields) {
            if (!value->isEmpty()) {
                writer.writeAttribute(QLatin1String(name), *value);
            }
        }
        for (const DeviceService& service : device.services) {
            writer.writeEmptyElement(QStringLiteral("service"));
            writer.writeAttribute(QStringLiteral("name"), serviceName(service));
            // The Tools open the known kinds (B7); a file of an earlier version has only this, not the name.
            if (service.kind != DeviceService::Kind::Other) {
                writer.writeAttribute(QStringLiteral("kind"), serviceKindName(service.kind));
            }
            writer.writeAttribute(QStringLiteral("port"), QString::number(service.port));
            writer.writeAttribute(QStringLiteral("protocol"), service.protocol == DeviceService::Protocol::Udp
                                                                  ? QStringLiteral("UDP")
                                                                  : QStringLiteral("TCP"));
            writer.writeAttribute(QStringLiteral("banner"), service.banner);
            if (!service.recognized.isEmpty()) {
                writer.writeAttribute(QStringLiteral("fingerprint"), service.recognized);
            }
            if (!service.unrecognized.isEmpty()) {
                writer.writeAttribute(QStringLiteral("not-recognized"), service.unrecognized);
            }
            if (!service.shown.isEmpty()) {
                writer.writeAttribute(QStringLiteral("shown"), service.shown);
            }
        }
        for (const DeviceShare& share : device.shares) {
            writer.writeEmptyElement(QStringLiteral("share"));
            writer.writeAttribute(QStringLiteral("name"), share.name);
            writer.writeAttribute(QStringLiteral("printer"), share.isPrinter ? QStringLiteral("yes") : QStringLiteral("no"));
            writer.writeAttribute(QStringLiteral("remark"), share.remark);
        }
        writer.writeEndElement();
    }
    writer.writeEndElement();
    writer.writeEndDocument();
    return xml;
}

std::optional<QList<Device>> fromXml(const QByteArray& xml)
{
    QList<Device> devices;
    // Per device: whether the file says if its ports were asked.
    QList<bool> saysAsked;
    QXmlStreamReader reader(xml);
    bool sawList = false;
    while (!reader.atEnd()) {
        if (!reader.readNextStartElement()) {
            continue;
        }
        const QXmlStreamAttributes attributes = reader.attributes();
        if (reader.name() == QLatin1String("devices")) {
            sawList = true;
        } else if (reader.name() == QLatin1String("device")) {
            Device device;
            device.address = QHostAddress(attributes.value(QStringLiteral("ip")).toString());
            if (device.address.isNull()) {
                reader.skipCurrentElement();
                continue;
            }
            device.status = statusFromKey(attributes.value(QStringLiteral("status")));
            device.name = attributes.value(QStringLiteral("name")).toString();
            device.givenName = attributes.value(QStringLiteral("given-name")).toString();
            device.mac = attributes.value(QStringLiteral("mac")).toString();
            device.manufacturer = attributes.value(QStringLiteral("manufacturer")).toString();
            device.netbiosGroup = attributes.value(QStringLiteral("netbios-group")).toString();
            device.user = attributes.value(QStringLiteral("user")).toString();
            device.date = attributes.value(QStringLiteral("date")).toString();
            device.comment = attributes.value(QStringLiteral("comment")).toString();
            device.portsAsked = attributes.value(QStringLiteral("ports-asked")) == QLatin1String("yes");
            saysAsked.append(attributes.hasAttribute(QStringLiteral("ports-asked")));
            devices.append(device);
        } else if (reader.name() == QLatin1String("service") && !devices.isEmpty()) {
            const DeviceService::Kind kind = kindFromName(attributes.value(QStringLiteral("kind")));
            QString name = attributes.value(QStringLiteral("name")).toString();
            if (name.isEmpty()) {
                name = serviceKindName(kind);
            }
            devices.last().services.append(
                {.name = name,
                 .kind = kind,
                 .port = static_cast<quint16>(attributes.value(QStringLiteral("port")).toUInt()),
                 .protocol = attributes.value(QStringLiteral("protocol")) == QLatin1String("UDP")
                                 ? DeviceService::Protocol::Udp
                                 : DeviceService::Protocol::Tcp,
                 .banner = attributes.value(QStringLiteral("banner")).toString(),
                 .recognized = attributes.value(QStringLiteral("fingerprint")).toString(),
                 .unrecognized = attributes.value(QStringLiteral("not-recognized")).toString(),
                 .shown = attributes.value(QStringLiteral("shown")).toString()});
            reader.skipCurrentElement();
        } else if (reader.name() == QLatin1String("share") && !devices.isEmpty()) {
            devices.last().shares.append({.name = attributes.value(QStringLiteral("name")).toString(),
                                          .isPrinter = attributes.value(QStringLiteral("printer")) == QLatin1String("yes"),
                                          .remark = attributes.value(QStringLiteral("remark")).toString()});
            reader.skipCurrentElement();
        } else {
            reader.skipCurrentElement();
        }
    }
    if (reader.hasError() || !sawList) {
        return std::nullopt;
    }
    // A file of an earlier version: a device with rows had its ports asked; one without counts as not asked.
    for (qsizetype at = 0; at < devices.size(); ++at) {
        if (!saysAsked.at(at)) {
            devices[at].portsAsked = !devices.at(at).services.isEmpty() || !devices.at(at).shares.isEmpty();
        }
    }
    return devices;
}

QByteArray toCsv(const QList<Device>& devices, const QList<ExportColumn>& columns, bool comma)
{
    const QChar separator = comma ? QLatin1Char(',') : QLatin1Char(';');
    QStringList lines;
    QStringList headings;
    for (const ExportColumn& column : columns) {
        headings.append(csvField(column.heading, separator));
    }
    // A CSV line has no room under it: the services stand in a last column of their own.
    headings.append(csvField(QCoreApplication::translate("DeviceExport", "Services"), separator));
    lines.append(headings.join(separator));
    for (const Device& device : devices) {
        QStringList fields;
        for (const ExportColumn& column : columns) {
            fields.append(csvField(column.text(device), separator));
        }
        fields.append(csvField(servicesText(device), separator));
        lines.append(fields.join(separator));
    }
    return (lines.join(QStringLiteral("\r\n")) + QStringLiteral("\r\n")).toUtf8();
}

} // namespace chrono_ip_scanner
