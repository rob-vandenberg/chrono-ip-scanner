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

#include "name_dialog.h"

#include "window_spacing.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// name_dialog.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: Initial release

namespace chrono_ip_scanner {

NameDialog::NameDialog(const QString& title, const QString& question, const QString& name, QWidget* parent)
    : FixedDialog(parent)
    , m_name(new QLineEdit(name))
{
    setWindowTitle(title);
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setMinimumWidth(fontMetrics().averageCharWidth() * 40);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(question));
    layout->addWidget(m_name);
    layout->addWidget(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    m_name->selectAll();
    m_name->setFocus();
}

QString NameDialog::name() const
{
    return m_name->text();
}

QString NameDialog::ask(QWidget* parent, const QString& title, const QString& question, const QString& name, bool* ok)
{
    NameDialog dialog(title, question, name, parent);
    const bool accepted = dialog.exec() == QDialog::Accepted;
    if (ok != nullptr) {
        *ok = accepted;
    }
    return accepted ? dialog.name() : QString();
}

} // namespace chrono_ip_scanner
