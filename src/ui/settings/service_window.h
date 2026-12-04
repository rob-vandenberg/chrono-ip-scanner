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

#include "app_links.h"
#include "scan_profiles.h"
#include "service_list.h"

#include <QDialog>

// --- Version ------------------------------------------------------------
// service_window.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: "Application:": the app links that open the service, the default chosen (changelist BZ)
// v1.2.75: done folds the conversation before the window goes
// v1.0.48: In profiles:, every profile with a tick
// v1.0.47: Initial release

class QListWidget;
class QPushButton;

namespace chrono_ip_scanner {

class ServiceEditor;

// The window of one service (REQUIREMENTS.md, B10.4.1): New service and Edit open it; OK keeps the fields and the
// profiles ticked, Cancel leaves the service as it was. OK waits until the service is right.
class ServiceWindow : public QDialog
{
    Q_OBJECT

public:
    // links: the app links, of which "Application:" shows those that open the service.
    ServiceWindow(const ServiceEntry& service, const ServiceList& list, const QList<ScanProfile>& profiles,
                  QWidget* parent = nullptr, const AppLinks& links = {});
    // The service as the fields hold it, its name trimmed.
    ServiceEntry service() const;
    // The keys of the profiles ticked in "In profiles:"; All services is not among them.
    QStringList tickedProfiles() const;
    // The key of the app link chosen in "Application:"; empty when no app link opens the service.
    QString chosenApplication() const;

public:
    // Folds the conversation first, so the kept size is that of a closed one.
    void done(int result) override;

private:
    void showOk();
    // The app links that open the service as its type is now; the one chosen stays chosen while it still opens it.
    void showApplications();

    AppLinks m_links;
    QString m_key;
    QString m_shownType;
    ServiceEditor* m_editor;
    QListWidget* m_profiles;
    QPushButton* m_ok;
};

} // namespace chrono_ip_scanner
