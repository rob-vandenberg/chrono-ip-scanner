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
#include "settings/program_scale.h"

#include "settings/service_editor.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// service_window.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: A window: minimize, maximize and close (changelist DF)
// v1.3.114: "Application:": the app links that open the service, the default chosen (changelist BZ)
// v1.2.85: OK waits for the conversation's message too (isRight)
// v1.2.79: 640 wide at 100%
// v1.2.77: A service with a conversation opens with it showing
// v1.2.76: The profiles beside the fields, the conversation below over the full width; about 600 wide
// v1.2.75: Two columns: the fields and the conversation left, "Used in these profiles:" right; about 800 wide
// v1.1.69: All services a profile like the others: its tick can be changed
// v1.1.66: The spacing standard (12 around, 24 above the buttons)
// v1.1.65: Tab from the ports to the profiles, OK and Cancel
// v1.0.48: In profiles:, every profile with a tick
// v1.0.47: Initial release

namespace chrono_ip_scanner {

ServiceWindow::ServiceWindow(const ServiceEntry& service, const ServiceList& list, const QList<ScanProfile>& profiles,
                             QWidget* parent, const AppLinks& links)
    : QDialog(parent)
    , m_links(links)
    , m_key(service.key)
    , m_editor(new ServiceEditor)
    , m_profiles(new QListWidget)
{
    setWindowTitle(service.key.isEmpty() ? tr("New service") : tr("Edit service"));
    // A window, its content of variable length: minimize, maximize and close (application-requirements.md, 2.1).
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    // The owner's layout (3 December 2026): the fields with the profiles beside them, the conversation below over the
    // whole width.
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_editor, 1);
    auto* side = new QWidget;
    auto* right = new QVBoxLayout(side);
    right->setContentsMargins(0, 0, 0, 0);
    // Every profile with a tick, All services too (a profile like the others). A new service starts in no profile.
    right->addWidget(new QLabel(tr("Used in these profiles:")));
    m_profiles->setObjectName(QStringLiteral("profiles"));
    m_profiles->setSelectionMode(QAbstractItemView::NoSelection);
    for (const ScanProfile& profile : sortedProfiles(profiles)) {
        auto* item = new QListWidgetItem(profile.name, m_profiles);
        item->setData(Qt::UserRole, profile.key);
        const bool on = !service.key.isEmpty() && profile.services.contains(service.key);
        item->setCheckState(on ? Qt::Checked : Qt::Unchecked);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    }
    // As high as the fields: it scrolls when there are more profiles than fit.
    m_profiles->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
    right->addWidget(m_profiles, 1);
    m_editor->setBeside(side);
    layout->addWidget(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
    m_editor->showService(service, list);
    // Tab goes from the last line of ports to Application, the profiles, then to OK and Cancel.
    m_editor->setTabAfter(m_editor->applicationChoice());
    setTabOrder(m_editor->applicationChoice(), m_profiles);
    setTabOrder(m_profiles, m_ok);
    showApplications();
    connect(m_editor, &ServiceEditor::edited, this, &ServiceWindow::showApplications);
    m_editor->focusName();
    connect(m_editor, &ServiceEditor::edited, this, &ServiceWindow::showOk);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    showOk();
    // 640 wide at 100%; as high as its content, the conversation closed (the owner, 3 December 2026).
    resize(scaledSize(640), height());
    m_editor->foldConversation();
    // Once the window stands at its kept (closed) size, a service with a conversation opens it and grows to fit.
    QMetaObject::invokeMethod(m_editor, &ServiceEditor::showOwnConversation, Qt::QueuedConnection);
}

void ServiceWindow::done(int result)
{
    // The window's kept size is always that of the closed conversation: it opens closed (B10.4.1).
    m_editor->foldConversation();
    QDialog::done(result);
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
    m_ok->setEnabled(m_editor->isRight());
}

QString ServiceWindow::chosenApplication() const
{
    const QComboBox* choice = m_editor->applicationChoice();
    return choice->isEnabled() ? choice->currentData().toString() : QString();
}

void ServiceWindow::showApplications()
{
    const QString type = m_editor->service().type;
    if (type == m_shownType) {
        return;
    }
    m_shownType = type;
    QComboBox* choice = m_editor->applicationChoice();
    const QString kept = chosenApplication();
    const QSignalBlocker quiet(choice);
    choice->clear();
    // Only the app links that open this service (the owner, Q208); none: nothing to choose.
    const QList<AppLink> found = m_links.linksFor(m_key, type);
    if (found.isEmpty()) {
        choice->addItem(tr("No application"));
        choice->setEnabled(false);
        return;
    }
    for (const AppLink& link : found) {
        choice->addItem(link.name, link.key);
    }
    choice->setEnabled(true);
    int at = choice->findData(kept);
    if (at < 0) {
        const AppLink* chosen = m_links.defaultFor(m_key, type);
        at = chosen != nullptr ? choice->findData(chosen->key) : 0;
    }
    choice->setCurrentIndex(std::max(at, 0));
}

} // namespace chrono_ip_scanner
