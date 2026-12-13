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

#include "c_about_box.h"
#include "program_restart.h"
#include "update_available_dialog.h"
#include "updater.h"

#include <QApplication>
#include <QTimer>

// --- Version ------------------------------------------------------------
// main_window_updates.cpp 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: The About box is the shared CAboutBox (changelist DM)
// v1.5.152: After a check by hand the update window is modal (changelist DJ)
// v1.5.131: Restart through the one restart function, without closing any window (changelist CO)
// v0.0.30: Only Restart closes the program after the install
// v0.0.29: Initial release: the update of Part A section 11 in the main window

namespace chrono_ip_scanner {

namespace {

// How often a found update looks again whether it can be shown.
constexpr int lookAgainMilliseconds = 1000;

} // namespace

void MainWindow::makeUpdates()
{
    m_updater = new Updater(m_settings, this);
    connect(m_updater, &Updater::offered, this, &MainWindow::offerUpdate);
    // Restart after the install, through the program's one restart (application-requirements.md, section 11.5): a
    // running scan stops, the places are kept, and the event loop ends without asking any window to close.
    connect(m_updater, &Updater::quitRequested, this, [this] {
        stopScan();
        keepPlaces();
        requestRestart(false);
    });
    // Windows: the setup closes the program and starts the new version itself, so no helper.
    connect(m_updater, &Updater::setupStarted, this, [this] {
        stopScan();
        keepPlaces();
        QCoreApplication::exit(0);
    });
    m_updater->startAutomaticChecks();
}

void MainWindow::offerUpdate(bool byHand)
{
    if (m_updateDialog == nullptr) {
        m_updateDialog = new UpdateAvailableDialog(*m_updater, this);
    }
    if (byHand) {
        // Asked for in the About box: the About box closes and the update comes forward.
        if (m_about != nullptr) {
            m_about->close();
        }
        m_updateWaiting = false;
        m_updateDialog->showInFront();
        return;
    }
    if (!m_updateDialog->isVisible()) {
        m_updateWaiting = true;
        offerWaitingUpdate();
    }
}

void MainWindow::offerWaitingUpdate()
{
    if (!m_updateWaiting || m_updater->state() != Updater::State::Available) {
        m_updateWaiting = false;
        return;
    }
    // Only while the main window is on screen and no other dialog box waits for an answer (Part A 11.4.4).
    if (!isVisible() || isMinimized() || QApplication::activeModalWidget() != nullptr) {
        QTimer::singleShot(lookAgainMilliseconds, this, &MainWindow::offerWaitingUpdate);
        return;
    }
    m_updateWaiting = false;
    m_updateDialog->showQuietly();
}

} // namespace chrono_ip_scanner
