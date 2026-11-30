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
// about_box.h 0.0.12

// --- Version history ----------------------------------------------------
// v0.0.12: Initial release

class QNetworkAccessManager;
class QPlainTextEdit;
class QPushButton;
class QSettings;

namespace chrono_ip_scanner {

// Help > About... and F1 (REQUIREMENTS.md, Part A section 10, B12): a window, not a dialog box, since it holds the
// licence text: it can be resized and comes back at its size and place.
class AboutBox : public QDialog
{
    Q_OBJECT

public:
    AboutBox(QSettings& settings, QWidget* parent = nullptr);

    QString licenceText() const;
    QPushButton* checkButton() const { return m_check; }

protected:
    void done(int result) override;

private:
    void checkForUpdate();

    QSettings& m_settings;
    QPlainTextEdit* m_licence;
    QPushButton* m_check;
    QNetworkAccessManager* m_network = nullptr;
};

} // namespace chrono_ip_scanner
