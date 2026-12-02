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

#include "shutdown_dialog.h"
#include "window_spacing.h"

#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// shutdown_dialog.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: The spacing standard (12 around, 24 above the buttons)
// v0.0.10: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int standardTimeout = 60;
constexpr int longestTimeout = 600;
// The message box's size, in pixels at 100%: it is a fixed part of a dialog box.
constexpr int messageWidth = 250;
constexpr int messageHeight = 190;

} // namespace

ShutdownDialog::ShutdownDialog(QWidget* parent)
    : FixedDialog(parent)
    , m_authenticate(new QCheckBox(tr("Use Windows authentication")))
    , m_user(new QLineEdit)
    , m_password(new QLineEdit)
    , m_timeout(new QSpinBox)
    , m_message(new QPlainTextEdit)
    , m_forced(new QCheckBox(tr("Forced shutdown")))
    , m_reboot(new QCheckBox(tr("Reboot")))
{
    setWindowTitle(tr("Shutdown options"));
    m_password->setEchoMode(QLineEdit::Password);
    m_timeout->setRange(0, longestTimeout);
    m_timeout->setValue(standardTimeout);
    setScaledFixedSize(m_message, QSize(messageWidth, messageHeight));
    // Without Windows authentication the user name and password are not used, and greyed (capture 35).
    const auto showAuthentication = [this](bool used) {
        m_user->setEnabled(used);
        m_password->setEnabled(used);
    };
    showAuthentication(false);
    connect(m_authenticate, &QCheckBox::toggled, this, showAuthentication);

    auto* form = new QFormLayout;
    form->addRow(m_authenticate);
    form->addRow(tr("User name:"), m_user);
    form->addRow(tr("Password:"), m_password);
    form->addRow(tr("Timeout (sec):"), m_timeout);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel(tr("Message:")));
    layout->addWidget(m_message);
    layout->addWidget(m_forced);
    layout->addWidget(m_reboot);
    auto* buttons = new QDialogButtonBox;
    QPushButton* shutdown = buttons->addButton(tr("Shutdown"), QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    shutdown->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
}

ShutdownRequest ShutdownDialog::request(const QString& address) const
{
    return {.address = address,
            .authenticate = m_authenticate->isChecked(),
            .user = m_user->text().trimmed(),
            .password = m_password->text(),
            .timeoutSeconds = m_timeout->value(),
            .message = m_message->toPlainText().trimmed(),
            .forced = m_forced->isChecked(),
            .reboot = m_reboot->isChecked()};
}

} // namespace chrono_ip_scanner
