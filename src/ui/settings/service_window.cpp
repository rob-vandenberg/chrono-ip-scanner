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

#include "settings/service_editor.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// service_window.cpp 1.0.47

// --- Version history ----------------------------------------------------
// v1.0.47: Initial release

namespace chrono_ip_scanner {

ServiceWindow::ServiceWindow(const ServiceEntry& service, const ServiceList& list, QWidget* parent)
    : QDialog(parent)
    , m_editor(new ServiceEditor)
{
    setWindowTitle(service.key.isEmpty() ? tr("New service") : tr("Edit service"));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_editor);
    layout->addStretch(1);
    layout->addWidget(buttons);
    m_editor->showService(service, list);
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

void ServiceWindow::showOk()
{
    m_ok->setEnabled(m_editor->service().problem().isEmpty());
}

} // namespace chrono_ip_scanner
