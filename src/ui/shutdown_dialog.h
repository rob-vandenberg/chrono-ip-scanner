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

#include "fixed_dialog.h"
#include "remote_shutdown.h"

// --- Version ------------------------------------------------------------
// shutdown_dialog.h 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release

class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

namespace chrono_ip_scanner {

// "Shutdown options" (REQUIREMENTS.md, B7.7): how the chosen Windows computers are shut down or restarted.
class ShutdownDialog : public FixedDialog
{
    Q_OBJECT

public:
    explicit ShutdownDialog(QWidget* parent = nullptr);

    // The request for one address, as the fields say.
    ShutdownRequest request(const QString& address) const;

    QCheckBox* authentication() const { return m_authenticate; }
    QLineEdit* userField() const { return m_user; }
    QLineEdit* passwordField() const { return m_password; }

private:
    QCheckBox* m_authenticate;
    QLineEdit* m_user;
    QLineEdit* m_password;
    QSpinBox* m_timeout;
    QPlainTextEdit* m_message;
    QCheckBox* m_forced;
    QCheckBox* m_reboot;
};

} // namespace chrono_ip_scanner
