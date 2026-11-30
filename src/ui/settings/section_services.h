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

#include "service_catalog.h"

#include <QList>

// --- Version ------------------------------------------------------------
// section_services.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

class QLineEdit;
class QSettings;
class QTreeWidget;
class QTreeWidgetItem;

namespace chrono_ip_scanner {

// Settings > Services (REQUIREMENTS.md, B10.4): the catalogue of services in groups that open and close, each group
// with a tick for all of its services, and a search field.
class ServicesSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit ServicesSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    void showDefaults() override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // Shows only the groups and services that hold the text, the groups open; empty, all of them, the groups closed.
    void search(const QString& text);
    void clicked(QTreeWidgetItem* item);
    template <typename Tick>
    void tickEach(Tick tick);

    QSettings& m_settings;
    QLineEdit* m_search;
    QTreeWidget* m_tree;
    QList<const CatalogService*> m_services; // by the number each service's item carries
    bool m_tickChanged = false;              // the click that is ending changed a tick
};

} // namespace chrono_ip_scanner
