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

#include <QDialog>

// --- Version ------------------------------------------------------------
// about_box.h 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: done() no longer stores the size: WindowPlace does (changelist DF)
// v1.4.127: The colours of its own theme, and a scroll bar beside the licence text (changelist CM)
// v0.0.29: Check for update uses the update of Part A section 11; its answers shown in the box
// v0.0.12: Initial release

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QScrollBar;
class QSettings;

namespace chrono_ip_scanner {

class Updater;

// Help > About... and F1 (REQUIREMENTS.md, Part A section 10, B12): a window, not a dialog box, since it holds the
// licence text: it can be resized and comes back at its size and place.
class AboutBox : public QDialog
{
    Q_OBJECT

public:
    AboutBox(QSettings& settings, Updater& updater, QWidget* parent = nullptr);

    QString licenceText() const;
    QPushButton* checkButton() const { return m_check; }
    // The update check's answer: checking, up to date, GitHub not reached, not installed from a package.
    QLabel* answerLabel() const { return m_answer; }

protected:
    // A change of the theme shows the box in its own colours of that theme; Home and End scroll the licence text.
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void showAnswer();
    // The colours of APPLICATION-REQUIREMENTS.md section 6, light or dark as the program is shown, at the scale in use.
    void showColors();

    QSettings& m_settings;
    Updater& m_updater;
    QPlainTextEdit* m_licence;
    QScrollBar* m_scrollBar;
    QPushButton* m_check;
    QLabel* m_answer;
};

} // namespace chrono_ip_scanner
