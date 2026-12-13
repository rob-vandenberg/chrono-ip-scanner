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

#include "settings/settings_section.h"

#include <QDialog>

class QCloseEvent;
class QKeyEvent;
class QShowEvent;

// --- Version ------------------------------------------------------------
// settings_window.h 1.5.154

// --- Version history ----------------------------------------------------
// v1.5.154: pageKey (changelist DL)
// v1.5.151: generalFit (changelist DI)
// v1.5.150: eventFilter, m_sizeChosen and m_general: the least height measured from General (changelist DH)
// v1.5.137: Sizes are content, the frame is no longer measured (changelist CU)
// v1.5.131: cancel() and closeEvent: the Unsaved changes warning (changelist CO)
// v1.2.96: showApply: Apply greyed while no change is pending
// v1.2.87: Apply: what OK does, without closing
// v1.1.70: No message label
// v1.1.66: First size and smallest size with the title bar included
// v1.0.51: keyPressEvent: Enter never presses OK, Esc asks first when something was changed
// v0.0.3: Initial release, adapted from Chrono Rename

class QListWidget;
class QPushButton;
class QScrollArea;
class QStackedWidget;

namespace chrono_ip_scanner {

// The settings: the sections as a list on the left, the fields of the chosen
// one on the right. Everything waits for OK or Apply, except the theme and the
// scale, which are seen at once and which Cancel puts back as they were at the
// last Apply.
class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsWindow(const SettingsContext& context, QWidget* parent = nullptr);

    void showSection(const QString& id);
    QString currentSection() const;
    SettingsSection* section(const QString& id) const;
    // Of the section shown.
    void restoreDefaults();

    void accept() override;
    // Undoes every change and closes, without asking.
    void reject() override;
    // Cancel, Esc and the close button: asks first when something is not saved, then saves or discards.
    void cancel();
    // What OK does, without closing: false when the person chose to stay with an edit not saved yet.
    bool apply();

signals:
    // Apply saved the settings: what shows them puts them in use, as after OK.
    void applied();

protected:
    void done(int result) override;
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    // Enter never presses OK; Esc asks first when something was changed (the owner, 2 December 2026).
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    // A new layout of General measures the least height again.
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void fitSidebar();
    // Apply is enabled while a section has a change that is not saved yet.
    void showApply();
    void fitToScale();
    void resizeToScale();
    void keepSmallest();
    // Page Up or Page Down for the sidebar: true when it opened the section before or after, or was at an end.
    bool pageKey(QObject* watched, const QKeyEvent* key);
    QSize generalFit() const;
    QSize withinScreen(const QSize& size) const;

    const SettingsContext m_context;
    QListWidget* m_sidebar;
    QStackedWidget* m_pages;
    QStringList m_ids;
    QList<SettingsSection*> m_sections;
    QPushButton* m_apply = nullptr;
    QSizeF m_sizeAtFullScale; // the person's own, as it is at 100%
    QSize m_givenSize;        // the one given for a scale, which is not the person's
    bool m_fitting = false;
    bool m_firstTime = false; // no size kept yet: centred again once the title bar is known
    bool m_sizeChosen = false; // the person gave the window a size: until then it is as small as General allows
    QWidget* m_general = nullptr; // General's page, whose height gives the window's least height
};

} // namespace chrono_ip_scanner
