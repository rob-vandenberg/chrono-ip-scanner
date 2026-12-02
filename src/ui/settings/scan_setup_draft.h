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

#include "scan_profiles.h"

#include <QObject>

#include <memory>

// --- Version ------------------------------------------------------------
// scan_setup_draft.h 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: settings()
// v1.0.37: The profiles too
// v1.0.35: Initial release

class QSettings;

namespace chrono_ip_scanner {

// The services as Settings > Services and Settings > Profiles show them while the Settings window is open: what
// changes there is kept only on OK (save), and Cancel leaves the settings file as it was. The sections of one
// settings file share one draft.
class ScanSetupDraft : public QObject
{
    Q_OBJECT

public:
    explicit ScanSetupDraft(QSettings& settings);
    static std::shared_ptr<ScanSetupDraft> shared(QSettings& settings);

    // Reads the settings file again; every change not saved is gone.
    void load();
    void save();

    const ServiceList& services() const { return m_setup.services; }
    // Services gone from the list leave every profile too.
    void setServices(const ServiceList& services);
    const ScanSetup& setup() const { return m_setup; }
    // The settings file the draft reads and saves.
    QSettings& settings() const { return m_settings; }
    const QList<ScanProfile>& profiles() const { return m_setup.profiles; }
    void setProfiles(const QList<ScanProfile>& profiles);

signals:
    // The services changed: a group or service added, changed, renamed or deleted.
    void servicesChanged();
    void profilesChanged();

private:
    QSettings& m_settings;
    ScanSetup m_setup;
};

} // namespace chrono_ip_scanner
