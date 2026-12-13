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
// fixed_dialog.cpp 1.5.161

// --- Version history ----------------------------------------------------
// v1.5.161: Centred by the content on the main window's content, no title bar or frame (changelist DN)
// v0.0.22: The centring shared with the windows
// v0.0.9: Initial release

namespace chrono_ip_scanner {

void centreOnMainWindow(QWidget* shown)
{
    // Measured by the content only, never the title bar and frame, which the desktop's theme and settings change: the
    // window's content centred on the main window's content (the owner, changelist DN).
    const QWidget* main = shown->parentWidget() != nullptr ? shown->parentWidget()->window() : nullptr;
    QRect over;
    if (main != nullptr && main->isVisible() && !main->isMinimized()) {
        over = main->geometry();
    } else if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        over = screen->availableGeometry();
    }
    if (!over.isValid()) {
        return;
    }
    const QSize content = shown->size();
    shown->setGeometry(QRect(over.center() - QPoint(content.width() / 2, content.height() / 2), content));
}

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
    centreOnMainWindow(this);
}

} // namespace chrono_ip_scanner
