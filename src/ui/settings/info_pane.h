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

#include <QObject>
#include <QString>

// --- Version ------------------------------------------------------------
// info_pane.h 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: Initial release: the info pane of Profiles, Services, for Settings > Fingerprints

class QLabel;
class QScrollArea;
class QSettings;
class QSplitter;
class QToolButton;
class QWidget;

namespace chrono_ip_scanner {

class ClosedPaneStrip;
class RoundButton;

// A pane right of a list that only shows (REQUIREMENTS.md, B10.3 and B10.6): the round (i) button opens and closes
// it, the handle between them (five dots) sets its width, and while it is closed an 8 pixels wide strip right of the
// list, with a tab, opens it. Open or closed and its width are kept under `key`.
class InfoPane : public QObject
{
public:
    InfoPane(QWidget* section, QWidget* list, QSettings& settings, const QString& key, bool openAtFirst);

    RoundButton* button() const { return m_button; }
    QSplitter* splitter() const { return m_split; }
    QLabel* text() const { return m_text; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void show(bool open);
    void placeStrip();
    int width() const;

    QWidget* m_section;
    QSettings& m_settings;
    QString m_openKey;
    QString m_widthKey;
    RoundButton* m_button;
    QLabel* m_text;
    QScrollArea* m_pane;
    QSplitter* m_split;
    ClosedPaneStrip* m_strip;
    QScrollArea* m_area = nullptr; // the page the section scrolls in, once it is in the window
    bool m_shown = false;          // opened or closed as it was left, once the list had its width
};

} // namespace chrono_ip_scanner
