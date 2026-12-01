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

#include "settings/scan_setup_draft.h"

#include <QSettings>

#include <map>

// --- Version ------------------------------------------------------------
// scan_setup_draft.cpp 1.0.37

// --- Version history ----------------------------------------------------
// v1.0.37: The profiles too
// v1.0.35: Initial release

namespace chrono_ip_scanner {

ScanSetupDraft::ScanSetupDraft(QSettings& settings)
    : m_settings(settings)
{
    load();
}

std::shared_ptr<ScanSetupDraft> ScanSetupDraft::shared(QSettings& settings)
{
    // One draft per settings file, as long as a section holds it.
    static std::map<QSettings*, std::weak_ptr<ScanSetupDraft>> drafts;
    std::shared_ptr<ScanSetupDraft> draft = drafts[&settings].lock();
    if (!draft) {
        draft = std::make_shared<ScanSetupDraft>(settings);
        drafts[&settings] = draft;
    }
    return draft;
}

void ScanSetupDraft::load()
{
    m_setup = readScanSetup(m_settings);
    emit servicesChanged();
    emit profilesChanged();
}

void ScanSetupDraft::save()
{
    writeScanSetup(m_settings, m_setup);
}

void ScanSetupDraft::setServices(const ServiceList& services)
{
    m_setup.services = services;
    const QList<ScanProfile> before = m_setup.profiles;
    m_setup.forgetGoneServices();
    emit servicesChanged();
    if (m_setup.profiles.size() != before.size()
        || !std::equal(before.cbegin(), before.cend(), m_setup.profiles.cbegin(),
                       [](const ScanProfile& one, const ScanProfile& other) { return one.services == other.services; })) {
        emit profilesChanged();
    }
}

void ScanSetupDraft::setProfiles(const QList<ScanProfile>& profiles)
{
    m_setup.profiles = profiles;
    emit profilesChanged();
}

} // namespace chrono_ip_scanner
