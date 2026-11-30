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

#include <QMainWindow>

// --- Version ------------------------------------------------------------
// main_window.h 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Settings > Options... opens the Settings window
// v0.0.2: Initial release: the title, the size and place kept between starts

class QSettings;


namespace chrono_ip_scanner {

class Appearance;
class SettingsWindow;

// The main window (REQUIREMENTS.md, B2).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QSettings& settings, Appearance& appearance, QWidget* parent = nullptr);

    // Settings > Options...: one Settings window, brought to the front when it is already open.
    SettingsWindow* showSettings();

    // A later start asked for this window: it comes to the front, also from the taskbar.
    void comeToFront(const QByteArray& activationToken);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    QSettings& m_settings;
    Appearance& m_appearance;
    SettingsWindow* m_settingsWindow = nullptr;
};

} // namespace chrono_ip_scanner
