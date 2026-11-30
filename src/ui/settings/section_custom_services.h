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

#include "settings/settings_section.h"

#include "custom_services.h"

// --- Version ------------------------------------------------------------
// section_custom_services.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

class QComboBox;
class QLabel;
class QSettings;

namespace chrono_ip_scanner {

class CustomServiceRows;

// Settings > Custom services (REQUIREMENTS.md, B10.5): the services of the person's own, edited in place, sorted,
// exported to and imported from a file. What changes here counts after OK; Cancel takes it back.
class CustomServicesSection : public SettingsSection
{
    Q_OBJECT

public:
    enum class SortBy { Name, Port, Protocol, Group };
    enum class Import { Add, Replace };

    explicit CustomServicesSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    // The services are the person's own: Restore defaults leaves them as they are.
    void showDefaults() override {}

    // The list as it stands in the section now.
    QList<CustomService> services() const;
    void sortBy(SortBy order);
    // Writes the file; returns why it could not, or nothing.
    QString exportTo(const QString& path);
    // Reads the file into the list; returns why it could not (then the list stays as it was), or nothing.
    QString importFrom(const QString& path, Import how);

private:
    void askExport();
    void askImport();
    void tell(const QString& text);

    QSettings& m_settings;
    QComboBox* m_sort;
    CustomServiceRows* m_rows;
    QLabel* m_message;
};

} // namespace chrono_ip_scanner
