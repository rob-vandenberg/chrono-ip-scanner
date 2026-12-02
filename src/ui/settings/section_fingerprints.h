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

#include <memory>

// --- Version ------------------------------------------------------------
// section_fingerprints.h 1.1.68

// --- Version history ----------------------------------------------------
// v1.1.68: No Restore predefined fingerprints...
// v1.1.66: A grid (Name, Ports, Protocol, Steps) with the info pane, as in Profiles, Services
// v1.1.64: Export and Import fingerprints; the menu inside the window
// v1.1.61: Initial release

class QTreeWidget;
class QTreeWidgetItem;
class QMenu;
class QPushButton;
class QSettings;
class QToolButton;

namespace chrono_ip_scanner {

class InfoPane;
class ScanSetupDraft;

// Settings > Fingerprints (REQUIREMENTS.md, B10.6): the fingerprints, with New..., Edit... and Delete, and Export
// fingerprints... and Import fingerprints... in the three dots. They are part of the services list, so OK and Cancel
// keep or take back them with the services.
class FingerprintsSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit FingerprintsSection(const SettingsContext& context);

    void load() override;
    void apply() override;
    void showDefaults() override;
    // Counted by Profiles, Services, which holds the same list.
    bool hasChanges() const override { return false; }

private:
    void showList(const QString& chosenKey = {});
    void showButtons();
    void askNew();
    void askEdit();
    void askDelete();
    void askExport();
    void askImport();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QStringList namesBut(const QString& key) const;
    QString chosenKey() const;
    void showDetails();
    void showShares();

    std::shared_ptr<ScanSetupDraft> m_draft;
    QTreeWidget* m_tree;
    InfoPane* m_pane = nullptr;
    double m_shares[4] = {0.46, 0.24, 0.16, 0.14}; // each column's part of the grid's width
    bool m_sharing = false;
    QPushButton* m_new;
    QPushButton* m_edit;
    QPushButton* m_remove;
    QToolButton* m_more;
    QMenu* m_moreMenu;
};

} // namespace chrono_ip_scanner
