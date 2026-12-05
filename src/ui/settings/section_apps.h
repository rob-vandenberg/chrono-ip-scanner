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
// section_apps.h 1.3.116

// --- Version history ----------------------------------------------------
// v1.3.116: A double-click on a card edits it; the card's menu opens right-aligned under its round button
// v1.3.114: Initial release: the app links as cards, each with its menu, and Add application (changelist BZ)

class QScrollArea;

namespace chrono_ip_scanner {

class AppLinksDraft;
class ScanSetupDraft;
struct AppLink;

// Settings > Apps (B10.5): one card per app link, in the order of their names, and [Add application] below them
// (the owner, topic Q195).
class AppsSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit AppsSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    void showDefaults() override;
    bool hasChanges() const override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void showCards();
    QWidget* card(const AppLink& link);
    // What the card says it opens: each whole type and each named service, a star where it is the default.
    QString opensText(const AppLink& link) const;
    // The named services the link opens that another link opens too: where a default can be chosen.
    QStringList sharedServices(const AppLink& link) const;
    void addLink();
    void editLink(const QString& key);
    void deleteLink(const QString& key);

    QSettings& m_settings;
    std::shared_ptr<AppLinksDraft> m_draft;
    std::shared_ptr<ScanSetupDraft> m_services;
    QScrollArea* m_scroll;
};

} // namespace chrono_ip_scanner
