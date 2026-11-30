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


#include "settings/settings_section_registry.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// settings_section_registry.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

SettingsSectionRegistry& SettingsSectionRegistry::instance()
{
    static SettingsSectionRegistry registry;
    return registry;
}

void SettingsSectionRegistry::add(SettingsSectionEntry entry)
{
    m_entries.append(std::move(entry));
}

QList<SettingsSectionEntry> SettingsSectionRegistry::entries() const
{
    QList<SettingsSectionEntry> sorted = m_entries;
    std::ranges::stable_sort(sorted, {}, &SettingsSectionEntry::position);
    return sorted;
}

} // namespace chrono_ip_scanner
