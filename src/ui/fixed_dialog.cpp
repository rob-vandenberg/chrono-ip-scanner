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

#include "fixed_dialog.h"

#include "settings/program_scale.h"

#include <QGuiApplication>
#include <QLayout>
#include <QScreen>

// --- Version ------------------------------------------------------------
// fixed_dialog.cpp 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Initial release

namespace chrono_ip_scanner {

FixedDialog::FixedDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    // Its size is what its contents ask at the scale in use: larger when scaled up, smaller when scaled down.
    whenScaled(this, [this] {
        if (isVisible()) {
            QMetaObject::invokeMethod(this, &FixedDialog::fitAndCentre, Qt::QueuedConnection);
        }
    });
}

void FixedDialog::showEvent(QShowEvent* event)
{
    fitAndCentre();
    QDialog::showEvent(event);
}

void FixedDialog::fitAndCentre()
{
    if (layout() != nullptr) {
        layout()->activate();
    }
    setFixedSize(sizeHint());
    const QWidget* main = parentWidget() != nullptr ? parentWidget()->window() : nullptr;
    QRect over;
    if (main != nullptr && main->isVisible() && !main->isMinimized()) {
        over = main->frameGeometry();
    } else if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        over = screen->availableGeometry();
    }
    if (over.isValid()) {
        move(over.center() - QPoint(width() / 2, height() / 2));
    }
}

} // namespace chrono_ip_scanner
