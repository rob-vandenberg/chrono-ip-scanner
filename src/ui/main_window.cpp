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

#include "main_window.h"

#include <QCloseEvent>
#include <QSettings>

// --- Version ------------------------------------------------------------
// main_window.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release: the title, the size and place kept between starts

namespace chrono_ip_scanner {

namespace {

const QString geometryKey = QStringLiteral("window/geometry");
// The reference program's outside size at its first start (REQUIREMENTS.md, B2.1); placed exactly in step S5.
constexpr int firstWidth = 1060;
constexpr int firstHeight = 760;

} // namespace

MainWindow::MainWindow(QSettings& settings, QWidget* parent)
    : QMainWindow(parent)
    , m_settings(settings)
{
    setWindowTitle(QStringLiteral("Chrono IP Scanner"));
    resize(firstWidth, firstHeight);
    // The size and place it had when it closed (REQUIREMENTS.md, Part A section 3); a damaged value is ignored.
    const QByteArray kept = m_settings.value(geometryKey).toByteArray();
    if (!kept.isEmpty()) {
        restoreGeometry(kept);
    }
}

void MainWindow::comeToFront(const QByteArray& activationToken)
{
    if (!activationToken.isEmpty()) {
        // Where Qt takes it from when a window is activated: on Wayland it lets this window come to the front.
        qputenv("XDG_ACTIVATION_TOKEN", activationToken);
    }
    if (isMinimized()) {
        showNormal();
    }
    show();
    raise();
    activateWindow();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    m_settings.setValue(geometryKey, saveGeometry());
    QMainWindow::closeEvent(event);
}

} // namespace chrono_ip_scanner
