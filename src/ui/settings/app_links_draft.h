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

#include <QObject>

#include <memory>

// --- Version ------------------------------------------------------------
// app_links_draft.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: Initial release: Settings > Apps and the Edit service window share one draft (changelist BZ)

class QSettings;

namespace chrono_ip_scanner {

// The app links as Settings > Apps and the Edit service window show them while the Settings window is open: kept only
// on OK (save); Cancel leaves the settings file as it was. Everything of one settings file shares one draft.
class AppLinksDraft : public QObject
{
    Q_OBJECT

public:
    explicit AppLinksDraft(QSettings& settings);
    static std::shared_ptr<AppLinksDraft> shared(QSettings& settings);

    // Reads the settings file again; every change not saved is gone.
    void load();
    void save();
    // Whether the draft differs from the settings file.
    bool differs() const;

    const AppLinks& links() const { return m_links; }
    void setLinks(const AppLinks& links);

signals:
    void changed();

private:
    QSettings& m_settings;
    AppLinks m_links;
};

} // namespace chrono_ip_scanner
