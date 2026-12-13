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

// --- Version ------------------------------------------------------------
// update_available_dialog.h 1.5.152

// --- Version history ----------------------------------------------------
// v1.5.152: showInFront; eventFilter: the automatic offer above the program's other windows (changelist DJ)
// v1.5.131: confirm; closeButton (changelist CO)
// v0.0.30: Close after the install closes only the box (the owner, Q31)
// v0.0.29: Initial release

class QDialogButtonBox;
class QLabel;
class QProgressBar;
class QPushButton;

namespace chrono_ip_scanner {

class Updater;

// The update's dialog box (REQUIREMENTS.md, Part A 11.4 to 11.6). It follows the update step by step: "Update
// available" (Download, Skip this update, Cancel; the download's progress and Stop), "Update downloaded" (Install,
// Close) and, once installed, Restart or Close. It closes by itself when there is nothing left to offer.
class UpdateAvailableDialog : public FixedDialog
{
    Q_OBJECT

public:
    explicit UpdateAvailableDialog(Updater& updater, QWidget* parent = nullptr);

    // Found by the automatic check: shown without blocking and without taking the keyboard from someone who is typing
    // (application-requirements.md, section 2.5 rule 4, the one exception). It stays so until one of its buttons is
    // clicked; until then it stands above every other window of the program that opens.
    void showQuietly();
    // Modal to the main window, in front and with the keyboard, as every dialog box (section 2.5 rule 4): after a
    // check by hand, and as soon as Update leads on from the automatic offer.
    void showInFront();

    QPushButton* downloadButton() const { return m_download; }
    QPushButton* skipButton() const { return m_skip; }
    QPushButton* stopButton() const { return m_stop; }
    QPushButton* installButton() const { return m_install; }
    QPushButton* restartButton() const { return m_restart; }
    QPushButton* closeButton() const { return m_close; }
    QLabel* problemLabel() const { return m_problem; }

public slots:
    // Close, Later, Esc or the close button: nothing while the file downloads or the system installs; after the
    // install only the box closes, and any later check brings it back with Restart.
    void reject() override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // The window it stands above is the main window, as when it was made.
    void belongToMainWindow();
    void showState();
    void refit();
    // Download stopped, Installation cancelled: a box of its own with only Close.
    void confirm(const QString& title, const QString& text);

    Updater& m_updater;
    QLabel* m_message;
    QLabel* m_notes;
    QLabel* m_folder;
    QProgressBar* m_progress;
    QLabel* m_problem;
    QDialogButtonBox* m_buttons;
    QPushButton* m_skip;
    QPushButton* m_download;
    QPushButton* m_stop;
    QPushButton* m_install;
    QPushButton* m_restart;
    QPushButton* m_close;
};

} // namespace chrono_ip_scanner
