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

#include "settings/service_actions.h"
#include "c_message_box.h"

#include "file_dialogs.h"
#include "default_data.h"
#include "name_dialog.h"
#include "window_place.h"

#include "settings/app_links_draft.h"
#include "settings/scan_setup_draft.h"
#include "settings/service_window.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QMenu>
#include <QPushButton>
#include <QSaveFile>

#include <algorithm>

// --- Version ------------------------------------------------------------
// service_actions.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.5.131: Every file dialog is Qt's own, with the program's icons (changelist CO)
// v1.3.114: The Edit service window chooses the service's default app link (changelist BZ)
// v1.3.110: The translator's note on the text with %1 (changelist BV)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.75: The two-column service window keeps its place under a key of its own: the narrow window's size is not taken
// v1.2.73: The conversations come with their services: no fingerprints to take (D-016)
// v1.1.72: A Windows resource's row is renamed, deleted, moved and exported like a service's; several rows and groups
//          deleted at once
// v1.1.70: Import services... opens in the person's folder of the program's files
// v1.1.69: Import only adds; Restore Defaults reads the program's file and overwrites; no predefined group, no Restore predefined services
// v1.1.68: No deleted built-in fingerprints to keep
// v1.1.66: The name window is our own NameDialog
// v1.1.62: Export and Import carry the fingerprints; Replace keeps the person's own
// v1.1.61: Restore predefined services keeps the fingerprints
// v1.0.49: Several services deleted, moved and exported at once
// v1.0.48: The profiles ticked in the service window are kept with the service
// v1.0.47: Initial release: what Settings > Services did, for the section Profiles, Services

namespace chrono_ip_scanner {

namespace {

const QString proposedName = QStringLiteral("chrono-ip-scanner-services.json");

// Two groups of one name could not be told apart in the list or in the service's Group.
bool groupNameTaken(const ServiceList& list, const QString& name, const QString& except)
{
    return std::any_of(list.groups.cbegin(), list.groups.cend(), [&name, &except](const ServiceGroupEntry& each) {
        return each.key != except && each.name.compare(name, Qt::CaseInsensitive) == 0;
    });
}

} // namespace

ServiceActions::ServiceActions(ScanSetupDraft& draft, QWidget* parent)
    : QObject(parent)
    , m_draft(draft)
    , m_links(AppLinksDraft::shared(draft.settings()))
    , m_parent(parent)
{
}

void ServiceActions::newService(const QString& group)
{
    ServiceWindow window({.key = {}, .name = {}, .group = group, .lines = {}, .type = QStringLiteral("generic")},
                         m_draft.services(), m_draft.profiles(), m_parent, m_links->links());
    new WindowPlace(&window, m_draft.settings(), QStringLiteral("service-window/place"));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    ServiceEntry service = window.service();
    service.key = newServiceKey();
    ServiceList list = m_draft.services();
    list.services.append(service);
    m_draft.setServices(list);
    keepProfiles(service.key, window.tickedProfiles());
    keepApplication(service.key, service.type, window.chosenApplication());
    emit choose(service.key);
}

void ServiceActions::editService(const QString& key)
{
    const ServiceEntry* found = m_draft.services().service(key);
    if (found == nullptr) {
        return;
    }
    ServiceWindow window(*found, m_draft.services(), m_draft.profiles(), m_parent, m_links->links());
    // Its size and place as it was left (APPLICATION-REQUIREMENTS.md, section 2.2).
    new WindowPlace(&window, m_draft.settings(), QStringLiteral("service-window/place"));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    const ServiceEntry service = window.service();
    ServiceList list = m_draft.services();
    for (ServiceEntry& each : list.services) {
        if (each.key == key) {
            each = service;
        }
    }
    m_draft.setServices(list);
    keepProfiles(key, window.tickedProfiles());
    keepApplication(key, service.type, window.chosenApplication());
    emit choose(key);
}

void ServiceActions::keepApplication(const QString& service, const QString& type, const QString& chosen)
{
    if (chosen.isEmpty()) {
        return;
    }
    AppLinks links = m_links->links();
    // The same as now: nothing stored, so a window left as it was changes nothing.
    if (const AppLink* now = links.defaultFor(service, type); now != nullptr && now->key == chosen) {
        return;
    }
    links.setDefault(service, chosen);
    m_links->setLinks(links);
}

void ServiceActions::keepProfiles(const QString& service, const QStringList& ticked)
{
    QList<ScanProfile> profiles = m_draft.profiles();
    for (ScanProfile& profile : profiles) {
        profile.services.removeAll(service);
        if (ticked.contains(profile.key)) {
            profile.services.append(service);
        }
    }
    m_draft.setProfiles(profiles);
}

void ServiceActions::renameResource(const QString& key)
{
    const ResourceEntry* resource = m_draft.services().resource(key.mid(1));
    if (resource == nullptr) {
        return;
    }
    bool ok = false;
    const QString name = NameDialog::ask(m_parent, tr("Rename"), tr("New name:"), resource->name, &ok).trimmed();
    // A row needs a name: the old one stays.
    if (!ok || name.isEmpty()) {
        return;
    }
    ServiceList list = m_draft.services();
    for (ResourceEntry& each : list.resources) {
        if (each.key == resource->key) {
            each.name = name;
        }
    }
    m_draft.setServices(list);
    emit choose(key);
}

namespace {

// A row's name: a service's, or a Windows resource's ("#" and its key).
QString rowName(const ServiceList& list, const QString& key)
{
    if (key.startsWith(QLatin1Char('#'))) {
        const ResourceEntry* resource = list.resource(key.mid(1));
        return resource != nullptr ? resource->name : QString();
    }
    const ServiceEntry* service = list.service(key);
    return service != nullptr ? service->name : QString();
}

// The list without these rows and groups; a group goes with everything in it.
ServiceList without(ServiceList list, const QStringList& keys, const QStringList& groups)
{
    list.services.removeIf([&](const ServiceEntry& each) { return keys.contains(each.key) || groups.contains(each.group); });
    list.resources.removeIf([&](const ResourceEntry& each) {
        return keys.contains(QLatin1Char('#') + each.key) || groups.contains(each.group);
    });
    list.groups.removeIf([&groups](const ServiceGroupEntry& each) { return groups.contains(each.key); });
    return list;
}

} // namespace

void ServiceActions::deleteService(const QString& key)
{
    const QString name = rowName(m_draft.services(), key);
    if (name.isEmpty()) {
        return;
    }
    const int using_ = m_draft.setup().profilesUsing(key);
    // A service's question as it always was; a Windows resource's without the word "service".
    const bool service = !key.startsWith(QLatin1Char('#'));
    //: %1 is the name of the service or the row; %n is the number of profiles that tick it
    const QString text = using_ == 0 ? (service ? tr("Delete the service \"%1\"?").arg(name)
                                                : tr("Delete \"%1\"?").arg(name))
                         : service ? tr("Delete the service \"%1\"? It is ticked in %n profile(s).", nullptr, using_)
                                         .arg(name)
                                   : tr("Delete \"%1\"? It is ticked in %n profile(s).", nullptr, using_).arg(name);
    if (CMessageBox::question(m_parent, service ? tr("Delete service") : tr("Delete"), text, CMessageBox::Yes | CMessageBox::No, CMessageBox::No)
        != CMessageBox::Yes) {
        return;
    }
    m_draft.setServices(without(m_draft.services(), {key}, {}));
}

void ServiceActions::deleteServices(const QStringList& keys, const QStringList& groups)
{
    if (keys.size() == 1 && groups.isEmpty()) {
        deleteService(keys.first());
        return;
    }
    if (keys.isEmpty() && groups.size() == 1) {
        deleteGroup(groups.first());
        return;
    }
    if (keys.isEmpty() && groups.isEmpty()) {
        return;
    }
    // Every row that goes: the chosen ones and those of the chosen groups.
    const ServiceList list = m_draft.services();
    QStringList rows = keys;
    for (const QString& group : groups) {
        for (const ServiceEntry& service : list.servicesIn(group)) {
            rows.append(service.key);
        }
        for (const ResourceEntry& resource : list.resourcesIn(group)) {
            rows.append(QLatin1Char('#') + resource.key);
        }
    }
    rows.removeDuplicates();
    // As for one row: the question says how many of them a profile ticks (B10.4.2).
    const auto ticked = std::count_if(rows.cbegin(), rows.cend(),
                                      [this](const QString& key) { return m_draft.setup().profilesUsing(key) > 0; });
    const bool onlyServices = groups.isEmpty() && std::none_of(rows.cbegin(), rows.cend(), [](const QString& key) {
        return key.startsWith(QLatin1Char('#'));
    });
    QString text = onlyServices ? tr("Delete the %n chosen service(s)?", nullptr, static_cast<int>(rows.size()))
                   : groups.isEmpty()
                       ? tr("Delete the %n chosen row(s)?", nullptr, static_cast<int>(rows.size()))
                       //: %1 is the number of rows; %n is the number of groups
                       : tr("Delete the %1 chosen rows and %n group(s)?", nullptr, static_cast<int>(groups.size()))
                             .arg(rows.size());
    if (ticked > 0) {
        text += QLatin1Char(' ') + tr("%n of them are ticked in profiles.", nullptr, static_cast<int>(ticked));
    }
    if (CMessageBox::question(m_parent, onlyServices ? tr("Delete services") : tr("Delete"), text,
                              CMessageBox::Yes | CMessageBox::No, CMessageBox::No)
        != CMessageBox::Yes) {
        return;
    }
    m_draft.setServices(without(list, rows, groups));
}

void ServiceActions::moveServices(const QStringList& keys, const QString& group)
{
    ServiceList list = m_draft.services();
    bool moved = false;
    for (ServiceEntry& each : list.services) {
        if (keys.contains(each.key) && each.group != group) {
            each.group = group;
            moved = true;
        }
    }
    for (ResourceEntry& each : list.resources) {
        if (keys.contains(QLatin1Char('#') + each.key) && each.group != group) {
            each.group = group;
            moved = true;
        }
    }
    if (!moved) {
        return;
    }
    m_draft.setServices(list);
    // The moved services stay chosen together, for whatever comes next.
    emit chooseSeveral(keys);
}

void ServiceActions::newGroup()
{
    bool ok = false;
    const QString name = NameDialog::ask(m_parent, tr("New group"), tr("Name of the new group:"), QString(), &ok).trimmed();
    if (!ok || name.isEmpty()) {
        return;
    }
    if (groupNameTaken(m_draft.services(), name, {})) {
        CMessageBox::warning(m_parent, tr("New group"), tr("There is already a group named \"%1\".").arg(name));
        return;
    }
    ServiceList list = m_draft.services();
    const QString key = newServiceKey();
    list.groups.append({.key = key, .name = name});
    m_draft.setServices(list);
    emit choose(key);
}

void ServiceActions::renameGroup(const QString& key)
{
    const ServiceGroupEntry* group = m_draft.services().group(key);
    if (group == nullptr) {
        return;
    }
    bool ok = false;
    const QString name = NameDialog::ask(m_parent, tr("Rename group"), tr("New name of the group:"), group->name, &ok).trimmed();
    // A group needs a name: the old one stays.
    if (!ok || name.isEmpty()) {
        return;
    }
    if (groupNameTaken(m_draft.services(), name, key)) {
        CMessageBox::warning(m_parent, tr("Rename group"), tr("There is already a group named \"%1\".").arg(name));
        return;
    }
    ServiceList list = m_draft.services();
    for (ServiceGroupEntry& each : list.groups) {
        if (each.key == key) {
            each.name = name;
        }
    }
    m_draft.setServices(list);
    emit choose(key);
}

void ServiceActions::deleteGroup(const QString& key)
{
    const ServiceGroupEntry* group = m_draft.services().group(key);
    if (group == nullptr) {
        return;
    }
    const qsizetype services = m_draft.services().servicesIn(key).size();
    const qsizetype count = services + m_draft.services().resourcesIn(key).size();
    if (count > 0) {
        CMessageBox::information(m_parent, tr("Delete group"),
                                 //: %1 is the name of the group
                                 (count == services ? tr("The group \"%1\" still holds %n service(s).", nullptr,
                                                         static_cast<int>(count))
                                                          .arg(group->name)
                                                    : tr("The group \"%1\" still holds %n row(s).", nullptr,
                                                         static_cast<int>(count))
                                                          .arg(group->name))
                                     + QLatin1Char(' ') + tr("Move or delete them first."));
        return;
    }
    if (CMessageBox::question(m_parent, tr("Delete group"), tr("Delete the group \"%1\"?").arg(group->name),
                              CMessageBox::Yes | CMessageBox::No, CMessageBox::No)
        != CMessageBox::Yes) {
        return;
    }
    ServiceList list = m_draft.services();
    list.groups.removeIf([&key](const ServiceGroupEntry& each) { return each.key == key; });
    m_draft.setServices(list);
}

QString ServiceActions::exportTo(const QString& path, const QStringList& only)
{
    // Only the chosen services: with their groups, without the profiles, which may tick others.
    ServiceList list = m_draft.services();
    if (!only.isEmpty()) {
        list.services.removeIf([&only](const ServiceEntry& each) { return !only.contains(each.key); });
        list.resources.removeIf([&only](const ResourceEntry& each) { return !only.contains(QLatin1Char('#') + each.key); });
        list.groups.removeIf([&list](const ServiceGroupEntry& group) {
            return list.servicesIn(group.key).isEmpty() && list.resourcesIn(group.key).isEmpty();
        });
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(exportFile(list, only.isEmpty() ? profilesToJson(m_draft.profiles()) : QJsonArray()))
               < 0
        || !file.commit()) {
        //: %1 is the file's path, %2 the system's reason
        return tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    const qsizetype exported = list.services.size();
    emit message(tr("%n service(s) exported.", nullptr, static_cast<int>(exported)));
    return {};
}

QString ServiceActions::importFrom(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        //: %1 is the file's path, %2 the system's reason
        return tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    QString why;
    const std::optional<ScanSetupFile> read = readScanSetupFile(file.readAll(), &why);
    if (!read) {
        return why;
    }
    join(*read, false);
    const qsizetype count = read->services.services.size();
    emit message(tr("%n service(s) read from the file.", nullptr, static_cast<int>(count)) + QLatin1Char(' ')
                 + tr("OK keeps it; Cancel takes it back."));
    return {};
}

QString ServiceActions::restoreDefaults()
{
    QString why;
    const std::optional<ScanSetupFile> read = defaultServices(&why);
    if (!read) {
        return why;
    }
    join(*read, true);
    return {};
}

void ServiceActions::join(const ScanSetupFile& read, bool overwrite)
{
    // Import adds only what is not there yet; Restore Defaults overwrites what the file holds; the rest stays
    // (B10.4); each service comes with its conversation.
    QHash<QString, QString> renamed;
    ServiceList mine = m_draft.services();
    ServiceList theirs = read.services;
    m_draft.setServices(overwrite ? overwriteServiceList(mine, theirs, &renamed) : addServiceList(mine, theirs, &renamed));
    // The file's profiles, ticking the services by the keys they have now.
    if (!read.profiles.isEmpty()) {
        QList<ScanProfile> profiles = profilesFromJson(read.profiles);
        for (ScanProfile& profile : profiles) {
            for (QString& service : profile.services) {
                service = renamed.value(service, service);
            }
        }
        ScanSetup setup{.services = m_draft.services(),
                        .profiles = overwrite ? addProfiles(m_draft.profiles(), profiles)
                                              : addNewProfiles(m_draft.profiles(), profiles)};
        setup.forgetGoneServices();
        m_draft.setProfiles(setup.profiles);
    }
}

void ServiceActions::exportServices(const QStringList& only)
{
    const QString path = chooseFileToSave(m_parent, tr("Export services"),
                                                      QDir::home().filePath(proposedName), tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (const QString why = exportTo(path, only); !why.isEmpty()) {
        CMessageBox::warning(m_parent, tr("Export services"), why);
    }
}

void ServiceActions::importServices()
{
    const QString path = chooseFileToOpen(m_parent, tr("Import services"), importFolder(),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (const QString why = importFrom(path); !why.isEmpty()) {
        CMessageBox::warning(m_parent, tr("Import services"),
                             //: %1 is why the file could not be imported
                             tr("Nothing was imported. %1").arg(why));
    }
}

} // namespace chrono_ip_scanner
