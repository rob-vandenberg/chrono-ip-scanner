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

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// app_links.cpp 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: Initial release: the app links of Settings > Apps and one default per service (changelist BZ, topic Q195)

namespace chrono_ip_scanner {

namespace {

const QString linksKey = QStringLiteral("apps/links");
const QString defaultsKey = QStringLiteral("apps/defaults");
// The four fields of Settings > Apps before app links (changelist BX); read once, to carry a chosen program over.
const QString oldSsh = QStringLiteral("misc/ssh");
const QString oldTelnet = QStringLiteral("misc/telnet");
const QString oldFtp = QStringLiteral("misc/ftp");
const QString oldHttp = QStringLiteral("misc/http");

QStringList strings(const QJsonValue& value)
{
    QStringList list;
    for (const QJsonValue& each : value.toArray()) {
        list.append(each.toString());
    }
    return list;
}

AppLink linkFromJson(const QJsonObject& object)
{
    return {.key = object.value(QLatin1String("key")).toString(),
            .name = object.value(QLatin1String("name")).toString(),
            .associated = object.value(QLatin1String("associated")).toBool(),
            .program = object.value(QLatin1String("program")).toString(),
            .options = object.value(QLatin1String("options")).toString(),
            .inTerminal = object.value(QLatin1String("terminal")).toBool(),
            .services = strings(object.value(QLatin1String("services"))),
            .types = strings(object.value(QLatin1String("types")))};
}

QJsonObject linkToJson(const AppLink& link)
{
    return {{QStringLiteral("key"), link.key},
            {QStringLiteral("name"), link.name},
            {QStringLiteral("associated"), link.associated},
            {QStringLiteral("program"), link.program},
            {QStringLiteral("options"), link.options},
            {QStringLiteral("terminal"), link.inTerminal},
            {QStringLiteral("services"), QJsonArray::fromStringList(link.services)},
            {QStringLiteral("types"), QJsonArray::fromStringList(link.types)}};
}

// The program chosen in an old field becomes the link's program, given what that program was given before: the
// address, or for FTP and the web the whole address with its scheme.
void carryOver(QSettings& settings, AppLink& link, const QString& oldKey, const QString& value)
{
    const QString chosen = settings.value(oldKey).toString().trimmed();
    if (chosen.isEmpty()) {
        return;
    }
    link.associated = false;
    link.inTerminal = false;
    link.program = chosen;
    link.options = value;
}

} // namespace

bool opens(const AppLink& link, const QString& serviceKey, const QString& typeKey)
{
    return (!serviceKey.isEmpty() && link.services.contains(serviceKey))
           || (!typeKey.isEmpty() && link.types.contains(typeKey));
}

const AppLink* AppLinks::link(const QString& key) const
{
    for (const AppLink& each : links) {
        if (each.key == key) {
            return &each;
        }
    }
    return nullptr;
}

QList<AppLink> AppLinks::sortedLinks() const
{
    QList<AppLink> sorted = links;
    std::stable_sort(sorted.begin(), sorted.end(), [](const AppLink& one, const AppLink& other) {
        return QString::localeAwareCompare(one.name, other.name) < 0;
    });
    return sorted;
}

QList<AppLink> AppLinks::linksFor(const QString& serviceKey, const QString& typeKey) const
{
    QList<AppLink> found;
    for (const AppLink& each : sortedLinks()) {
        if (opens(each, serviceKey, typeKey)) {
            found.append(each);
        }
    }
    return found;
}

const AppLink* AppLinks::defaultFor(const QString& serviceKey, const QString& typeKey) const
{
    if (const AppLink* chosen = link(defaults.value(serviceKey)); chosen != nullptr && opens(*chosen, serviceKey, typeKey)) {
        return chosen;
    }
    // Nothing chosen, or the chosen link is gone or no longer opens it: the first by name that opens it.
    const QList<AppLink> found = linksFor(serviceKey, typeKey);
    return found.isEmpty() ? nullptr : link(found.first().key);
}

void AppLinks::setDefault(const QString& serviceKey, const QString& linkKey)
{
    if (!serviceKey.isEmpty()) {
        defaults.insert(serviceKey, linkKey);
    }
}

QString AppLinks::newKey() const
{
    for (int number = 1;; ++number) {
        const QString key = QStringLiteral("link-%1").arg(number);
        if (link(key) == nullptr) {
            return key;
        }
    }
}

const QStringList& appValueNames()
{
    static const QStringList names = {QStringLiteral("ip"),           QStringLiteral("name"),
                                      QStringLiteral("mac"),          QStringLiteral("manufacturer"),
                                      QStringLiteral("workgroup"),    QStringLiteral("user"),
                                      QStringLiteral("port"),         QStringLiteral("service"),
                                      QStringLiteral("url")};
    return names;
}

bool hasAssociatedApplication(const QString& typeKey)
{
    return typeKey == QLatin1String("http") || typeKey == QLatin1String("https") || typeKey == QLatin1String("ftp");
}

AppLinks readyMadeLinks()
{
    AppLinks made;
    made.links = {
        {.key = QStringLiteral("ssh"), .name = QStringLiteral("SSH"), .associated = false,
         .program = QStringLiteral("ssh"), .options = QStringLiteral("-p {port} {ip}"), .inTerminal = true,
         .services = {}, .types = {QStringLiteral("ssh")}},
        {.key = QStringLiteral("telnet"), .name = QStringLiteral("Telnet"), .associated = false,
         .program = QStringLiteral("telnet"), .options = QStringLiteral("{ip} {port}"), .inTerminal = true,
         .services = {}, .types = {QStringLiteral("telnet")}},
        {.key = QStringLiteral("ftp"), .name = QStringLiteral("FTP"), .associated = true, .program = {},
         .options = {}, .inTerminal = false, .services = {}, .types = {QStringLiteral("ftp")}},
        {.key = QStringLiteral("web"), .name = QCoreApplication::translate("AppLinks", "Web browser"),
         .associated = true, .program = {}, .options = {}, .inTerminal = false, .services = {},
         .types = {QStringLiteral("http"), QStringLiteral("https")}},
    };
    return made;
}

AppLinks readAppLinks(QSettings& settings)
{
    if (!settings.contains(linksKey)) {
        // The first start of app links: the ready-made ones, with the programs chosen before (the owner, Q196).
        AppLinks made = readyMadeLinks();
        carryOver(settings, made.links[0], oldSsh, QStringLiteral("{ip}"));
        carryOver(settings, made.links[1], oldTelnet, QStringLiteral("{ip}"));
        carryOver(settings, made.links[2], oldFtp, QStringLiteral("{url}"));
        carryOver(settings, made.links[3], oldHttp, QStringLiteral("{url}"));
        return made;
    }
    AppLinks stored;
    const QJsonArray links = QJsonDocument::fromJson(settings.value(linksKey).toByteArray()).array();
    for (const QJsonValue& each : links) {
        AppLink link = linkFromJson(each.toObject());
        if (!link.key.isEmpty() && stored.link(link.key) == nullptr) {
            stored.links.append(link);
        }
    }
    const QJsonObject defaults = QJsonDocument::fromJson(settings.value(defaultsKey).toByteArray()).object();
    for (auto at = defaults.begin(); at != defaults.end(); ++at) {
        stored.defaults.insert(at.key(), at.value().toString());
    }
    return stored;
}

void storeAppLinks(QSettings& settings, const AppLinks& links)
{
    QJsonArray array;
    for (const AppLink& each : links.links) {
        array.append(linkToJson(each));
    }
    QJsonObject defaults;
    for (auto at = links.defaults.begin(); at != links.defaults.end(); ++at) {
        // Only a default whose link still exists is kept.
        if (links.link(at.value()) != nullptr) {
            defaults.insert(at.key(), at.value());
        }
    }
    settings.setValue(linksKey, QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact)));
    settings.setValue(defaultsKey, QString::fromUtf8(QJsonDocument(defaults).toJson(QJsonDocument::Compact)));
}

QStringList fillOptions(const QString& options, const QHash<QString, QString>& values)
{
    static const QRegularExpression valueName(QStringLiteral("\\{([a-z]+)\\}"));
    QStringList arguments;
    // Split first, fill in after: a value never splits an argument, nor joins two.
    for (const QString& argument : QProcess::splitCommand(options)) {
        QString filled;
        qsizetype from = 0;
        for (QRegularExpressionMatchIterator it = valueName.globalMatch(argument); it.hasNext();) {
            const QRegularExpressionMatch match = it.next();
            filled += argument.mid(from, match.capturedStart() - from);
            const QString name = match.captured(1);
            filled += appValueNames().contains(name) ? values.value(name) : match.captured();
            from = match.capturedEnd();
        }
        filled += argument.mid(from);
        arguments.append(filled);
    }
    return arguments;
}

} // namespace chrono_ip_scanner
