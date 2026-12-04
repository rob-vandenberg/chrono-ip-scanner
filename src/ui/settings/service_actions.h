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

#include <QObject>
#include <QStringList>

#include <memory>

// --- Version ------------------------------------------------------------
// service_actions.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: The Edit service window chooses the service's default app link (changelist BZ)
// v1.2.73: The conversations come with the services (D-016)
// v1.1.72: A Windows resource's row ("#" and its key) is renamed, deleted, moved and exported like a service's;
//          several rows and groups deleted at once
// v1.1.69: Import only adds; restoreDefaults; no predefined group, no Restore predefined services
// v1.0.52: Requirement items written as "B10.3.1, item n"
// v1.0.49: Several services deleted, moved and exported at once
// v1.0.48: The profiles ticked in the service window
// v1.0.47: Initial release: what Settings > Services did, for the section Profiles, Services

class QMenu;
class QWidget;

namespace chrono_ip_scanner {

class AppLinksDraft;
class ScanSetupDraft;
struct ScanSetupFile;

// What is done to the services list of Settings > Profiles, Services (REQUIREMENTS.md, B10.3): services and groups
// added, changed and deleted, the list exported and imported, the program's services file read again. Each asks what it
// must ask, in a window over the section, and changes only the draft: OK of the Settings window keeps it.
class ServiceActions : public QObject
{
    Q_OBJECT

public:
    ServiceActions(ScanSetupDraft& draft, QWidget* parent);

    void newService(const QString& group);
    void editService(const QString& key);
    void deleteService(const QString& key);
    // A Windows resource ("#" and its key): its name.
    void renameResource(const QString& key);
    // Several at once, the chosen groups with all they hold: one question for all (B10.3.1, item 10).
    void deleteServices(const QStringList& keys, const QStringList& groups = {});
    // Into the group (empty: no group).
    void moveServices(const QStringList& keys, const QString& group);
    void newGroup();
    void renameGroup(const QString& key);
    // Refused while the group holds services (the owner, 2 December 2026).
    void deleteGroup(const QString& key);
    // Only these services when given, else the whole list.
    void exportServices(const QStringList& only = {});
    // Import services...: only what the list does not have yet is added (B10.4).
    void importServices();
    // Restore Defaults of Profiles, Services: the program's services file overwrites what it holds; why it could
    // not, or empty.
    QString restoreDefaults();
    // For the tests: no file window.
    QString exportTo(const QString& path, const QStringList& only = {});
    QString importFrom(const QString& path);

signals:
    // The row to show chosen after a change.
    void choose(const QString& key);
    // Several rows to show chosen, after a move.
    void chooseSeveral(const QStringList& keys);
    // A line for the person, after an export or an import.
    void message(const QString& text);

private:
    // The service ticked in exactly these profiles.
    void keepProfiles(const QString& service, const QStringList& ticked);
    // The app link chosen in "Application:" becomes the service's default, when it is another than now.
    void keepApplication(const QString& service, const QString& type, const QString& chosen);
    // The file's groups, services (with their conversations) and profiles into the draft: added, or overwriting what is the same.
    void join(const ScanSetupFile& read, bool overwrite);

    ScanSetupDraft& m_draft;
    std::shared_ptr<AppLinksDraft> m_links; // the draft Settings > Apps shows
    QWidget* m_parent;
};

} // namespace chrono_ip_scanner
