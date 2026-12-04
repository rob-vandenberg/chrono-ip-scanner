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

#include "settings/app_links_draft.h"

#include <QSettings>

#include <map>

// --- Version ------------------------------------------------------------
// app_links_draft.cpp 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: Initial release: Settings > Apps and the Edit service window share one draft (changelist BZ)

namespace chrono_ip_scanner {

AppLinksDraft::AppLinksDraft(QSettings& settings)
    : m_settings(settings)
{
    load();
}

std::shared_ptr<AppLinksDraft> AppLinksDraft::shared(QSettings& settings)
{
    // One draft per settings file, as long as something holds it.
    static std::map<QSettings*, std::weak_ptr<AppLinksDraft>> drafts;
    std::shared_ptr<AppLinksDraft> draft = drafts[&settings].lock();
    if (!draft) {
        draft = std::make_shared<AppLinksDraft>(settings);
        drafts[&settings] = draft;
    }
    return draft;
}

void AppLinksDraft::load()
{
    m_links = readAppLinks(m_settings);
    emit changed();
}

void AppLinksDraft::save()
{
    storeAppLinks(m_settings, m_links);
}

bool AppLinksDraft::differs() const
{
    return !(m_links == readAppLinks(m_settings));
}

void AppLinksDraft::setLinks(const AppLinks& links)
{
    m_links = links;
    emit changed();
}

} // namespace chrono_ip_scanner
