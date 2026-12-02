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
#include "name_dialog.h"
#include "window_place.h"

#include "settings/scan_setup_draft.h"
#include "settings/service_window.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHash>
#include <QJsonArray>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>

#include <algorithm>

// --- Version ------------------------------------------------------------
// service_actions.cpp 1.1.66

// --- Version history ----------------------------------------------------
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
    , m_parent(parent)
{
}

void ServiceActions::newService(const QString& group)
{
    ServiceWindow window({.key = {}, .name = {}, .group = group, .lines = {}, .type = QStringLiteral("generic")},
                         m_draft.services(), m_draft.profiles(), m_parent);
    new WindowPlace(&window, m_draft.settings(), QStringLiteral("service-window/geometry"));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    ServiceEntry service = window.service();
    service.key = newServiceKey();
    ServiceList list = m_draft.services();
    list.services.append(service);
    m_draft.setServices(list);
    keepProfiles(service.key, window.tickedProfiles());
    emit choose(service.key);
}

void ServiceActions::editService(const QString& key)
{
    const ServiceEntry* found = m_draft.services().service(key);
    if (found == nullptr) {
        return;
    }
    ServiceWindow window(*found, m_draft.services(), m_draft.profiles(), m_parent);
    // Its size and place as it was left (APPLICATION-REQUIREMENTS.md, section 2.2).
    new WindowPlace(&window, m_draft.settings(), QStringLiteral("service-window/geometry"));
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
    emit choose(key);
}

void ServiceActions::keepProfiles(const QString& service, const QStringList& ticked)
{
    QList<ScanProfile> profiles = m_draft.profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.isAllServices()) {
            continue;
        }
        profile.services.removeAll(service);
        if (ticked.contains(profile.key)) {
            profile.services.append(service);
        }
    }
    m_draft.setProfiles(profiles);
}

void ServiceActions::deleteService(const QString& key)
{
    const ServiceEntry* service = m_draft.services().service(key);
    if (service == nullptr) {
        return;
    }
    const int using_ = m_draft.setup().profilesUsing(key);
    const QString text = using_ == 0 ? tr("Delete the service \"%1\"?").arg(service->name)
                                     : (using_ == 1 ? tr("Delete the service \"%1\"? It is ticked in 1 profile.").arg(service->name)
                                                    : tr("Delete the service \"%1\"? It is ticked in %2 profiles.")
                                                          .arg(service->name)
                                                          .arg(using_));
    if (QMessageBox::question(m_parent, tr("Delete service"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    ServiceList list = m_draft.services();
    list.services.removeIf([&key](const ServiceEntry& each) { return each.key == key; });
    m_draft.setServices(list);
}

void ServiceActions::deleteServices(const QStringList& keys)
{
    if (keys.size() == 1) {
        deleteService(keys.first());
        return;
    }
    if (keys.isEmpty()) {
        return;
    }
    // As for one service: the question says how many of them a profile ticks (B10.4.2).
    const auto ticked = std::count_if(keys.cbegin(), keys.cend(),
                                      [this](const QString& key) { return m_draft.setup().profilesUsing(key) > 0; });
    QString text = tr("Delete the %1 chosen services?").arg(keys.size());
    if (ticked > 0) {
        text += QLatin1Char(' ') + (ticked == 1 ? tr("1 of them is ticked in a profile.")
                                                : tr("%1 of them are ticked in profiles.").arg(ticked));
    }
    if (QMessageBox::question(m_parent, tr("Delete services"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    ServiceList list = m_draft.services();
    list.services.removeIf([&keys](const ServiceEntry& each) { return keys.contains(each.key); });
    m_draft.setServices(list);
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
        QMessageBox::warning(m_parent, tr("New group"), tr("There is already a group named \"%1\".").arg(name));
        return;
    }
    ServiceList list = m_draft.services();
    const QString key = newServiceKey();
    list.groups.append({.key = key, .name = name});
    m_draft.setServices(list);
    emit choose(key);
}

void ServiceActions::fillPredefinedGroups(QMenu* menu)
{
    menu->clear();
    const ServiceList& list = m_draft.services();
    for (const ServiceGroup& group : serviceCatalog()) {
        const int missing = missingPredefined(list, group.key);
        QString text = group.name;
        if (list.group(group.key) != nullptr && missing > 0) {
            text = tr("%1 (%2 missing)").arg(group.name).arg(missing);
        }
        QAction* action = menu->addAction(text, this, [this, key = group.key] {
            m_draft.setServices(withPredefinedGroup(m_draft.services(), key));
            emit choose(key);
        });
        // A predefined group that is complete has nothing to add.
        action->setEnabled(list.group(group.key) == nullptr || missing > 0);
    }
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
        QMessageBox::warning(m_parent, tr("Rename group"), tr("There is already a group named \"%1\".").arg(name));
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
    const qsizetype count = m_draft.services().servicesIn(key).size();
    if (count > 0) {
        QMessageBox::information(m_parent, tr("Delete group"),
                                 (count == 1 ? tr("The group \"%1\" still holds 1 service.").arg(group->name)
                                             : tr("The group \"%1\" still holds %2 services.").arg(group->name).arg(count))
                                     + QLatin1Char(' ') + tr("Move or delete them first."));
        return;
    }
    if (QMessageBox::question(m_parent, tr("Delete group"), tr("Delete the group \"%1\"?").arg(group->name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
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
        list.groups.removeIf([&list](const ServiceGroupEntry& group) { return list.servicesIn(group.key).isEmpty(); });
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(exportFile(list, only.isEmpty() ? profilesToJson(m_draft.profiles()) : QJsonArray()))
               < 0
        || !file.commit()) {
        return tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    const qsizetype exported = list.services.size();
    emit message(exported == 1 ? tr("1 service exported.") : tr("%1 services exported.").arg(exported));
    return {};
}

QString ServiceActions::importFrom(const QString& path, Import how)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    QString why;
    const std::optional<ScanSetupFile> read = readScanSetupFile(file.readAll(), &why);
    if (!read) {
        return why;
    }
    QHash<QString, QString> renamed;
    // The file's fingerprints join; the person's own stay, also when the services are replaced (B10.4).
    ServiceList mine = m_draft.services();
    ServiceList theirs = read->services;
    takeFingerprints(mine, theirs);
    if (how == Import::Replace) {
        theirs.fingerprints = mine.fingerprints;
        theirs.removedFingerprints = mine.removedFingerprints;
        m_draft.setServices(theirs);
    } else {
        m_draft.setServices(addServiceList(mine, theirs, &renamed));
    }
    // The file's profiles, ticking the services by the keys they have now.
    if (!read->profiles.isEmpty()) {
        QList<ScanProfile> theirs = profilesFromJson(read->profiles);
        for (ScanProfile& profile : theirs) {
            for (QString& service : profile.services) {
                service = renamed.value(service, service);
            }
        }
        ScanSetup setup{.services = m_draft.services(),
                        .profiles = how == Import::Replace ? theirs : addProfiles(m_draft.profiles(), theirs)};
        setup.forgetGoneServices();
        m_draft.setProfiles(setup.profiles);
    }
    const qsizetype count = read->services.services.size();
    emit message((count == 1 ? tr("1 service read from the file.") : tr("%1 services read from the file.").arg(count))
                 + QLatin1Char(' ') + tr("OK keeps it; Cancel takes it back."));
    return {};
}

void ServiceActions::exportServices(const QStringList& only)
{
    const QString path = QFileDialog::getSaveFileName(m_parent, tr("Export services"),
                                                      QDir::home().filePath(proposedName), tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (const QString why = exportTo(path, only); !why.isEmpty()) {
        QMessageBox::warning(m_parent, tr("Export services"), why);
    }
}

void ServiceActions::importServices()
{
    const QString path = QFileDialog::getOpenFileName(m_parent, tr("Import services"), QDir::homePath(),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QMessageBox ask(QMessageBox::Question, tr("Import services"), tr("Add to your list, or replace your list?"),
                    QMessageBox::Cancel, m_parent);
    ask.setInformativeText(tr("Add: a service of the same name in the same group replaces yours; the others are "
                              "added. Replace: your list becomes the file's list."));
    QPushButton* add = ask.addButton(tr("Add"), QMessageBox::AcceptRole);
    QPushButton* replace = ask.addButton(tr("Replace"), QMessageBox::DestructiveRole);
    ask.setDefaultButton(add);
    ask.exec();
    if (ask.clickedButton() != add && ask.clickedButton() != replace) {
        return;
    }
    if (const QString why = importFrom(path, ask.clickedButton() == add ? Import::Add : Import::Replace); !why.isEmpty()) {
        QMessageBox::warning(m_parent, tr("Import services"), tr("Nothing was imported. %1").arg(why));
    }
}

void ServiceActions::restorePredefined()
{
    const auto answer = QMessageBox::question(
        m_parent, tr("Restore predefined services"),
        tr("Put back the predefined services? Your own services and groups, and your changes to the predefined ones, "
           "are lost. OK keeps this; Cancel takes it back."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        // The fingerprints are not services: they stay as they are (Settings > Fingerprints).
        ServiceList restored = predefinedServiceList();
        restored.fingerprints = m_draft.services().fingerprints;
        restored.removedFingerprints = m_draft.services().removedFingerprints;
        m_draft.setServices(restored);
    }
}

} // namespace chrono_ip_scanner
