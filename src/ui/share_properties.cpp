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

#include "share_properties.h"
#include "window_spacing.h"

#include "device_tools.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// share_properties.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: The spacing standard (12 around, 24 above the buttons)
// v0.0.9: Initial release

namespace chrono_ip_scanner {

ShareProperties::ShareProperties(const Device& device, const DeviceShare& share, QWidget* parent)
    : FixedDialog(parent)
{
    setWindowTitle(tr("%1 (%2) Properties").arg(share.name, device.address.toString()));
    auto* form = new QFormLayout;
    const auto add = [form](const QString& label, const QString& value) {
        auto* text = new QLabel(value);
        text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        form->addRow(label, text);
    };
    add(tr("Name:"), share.name);
    add(tr("Address:"), shareAddress(device, share.name));
    add(tr("Type:"), share.isPrinter ? tr("Printer") : tr("Shared folder"));
    add(tr("Computer:"), shownName(device));
    add(tr("Remark:"), share.remark);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
}

} // namespace chrono_ip_scanner
