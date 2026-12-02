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

#include "settings/service_window.h"
#include "window_spacing.h"

#include "settings/service_editor.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// service_window.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: The spacing standard (12 around, 24 above the buttons)
// v1.1.65: Tab from the ports to the profiles, OK and Cancel
// v1.0.48: In profiles:, every profile with a tick
// v1.0.47: Initial release

namespace chrono_ip_scanner {

ServiceWindow::ServiceWindow(const ServiceEntry& service, const ServiceList& list, const QList<ScanProfile>& profiles,
                             QWidget* parent)
    : QDialog(parent)
    , m_editor(new ServiceEditor)
    , m_profiles(new QListWidget)
{
    setWindowTitle(service.key.isEmpty() ? tr("New service") : tr("Edit service"));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_editor);
    // Every profile with a tick; All services asks every service: ticked, and nothing to change. A new service
    // starts in no profile.
    layout->addWidget(new QLabel(tr("In profiles:")));
    m_profiles->setObjectName(QStringLiteral("profiles"));
    m_profiles->setSelectionMode(QAbstractItemView::NoSelection);
    for (const ScanProfile& profile : sortedProfiles(profiles)) {
        auto* item = new QListWidgetItem(profile.name, m_profiles);
        item->setData(Qt::UserRole, profile.key);
        const bool on = profile.isAllServices() || (!service.key.isEmpty() && profile.services.contains(service.key));
        item->setCheckState(on ? Qt::Checked : Qt::Unchecked);
        item->setFlags(profile.isAllServices() ? Qt::ItemIsUserCheckable : Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    }
    layout->addWidget(m_profiles, 1);
    layout->addWidget(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
    m_editor->showService(service, list);
    // Tab goes from the last line of ports to the profiles, then to OK and Cancel.
    m_editor->setTabAfter(m_profiles);
    setTabOrder(m_profiles, m_ok);
    m_editor->focusName();
    connect(m_editor, &ServiceEditor::edited, this, &ServiceWindow::showOk);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    showOk();
}

ServiceEntry ServiceWindow::service() const
{
    ServiceEntry service = m_editor->service();
    service.name = service.name.trimmed();
    return service;
}

QStringList ServiceWindow::tickedProfiles() const
{
    QStringList keys;
    for (int at = 0; at < m_profiles->count(); ++at) {
        const QListWidgetItem* item = m_profiles->item(at);
        if (item->checkState() == Qt::Checked && (item->flags() & Qt::ItemIsEnabled)) {
            keys.append(item->data(Qt::UserRole).toString());
        }
    }
    return keys;
}

void ServiceWindow::showOk()
{
    m_ok->setEnabled(m_editor->service().problem().isEmpty());
}

} // namespace chrono_ip_scanner
