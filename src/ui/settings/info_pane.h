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

#include <functional>

// --- Version ------------------------------------------------------------
// info_pane.h 1.5.140

// --- Version history ----------------------------------------------------
// v1.5.140: The pane opens outward: the window grows by its width and shrinks again (changelist CX)
// v1.2.90: The pane and the (i) button come from the user: Profiles, Services and the main window's Details pane
// v1.1.66: Initial release: the info pane of Profiles, Services, for Settings > Fingerprints

class QScrollArea;
class QSettings;
class QSplitter;
class QToolButton;
class QWidget;

namespace chrono_ip_scanner {

class ClosedPaneStrip;

// A pane right of a list (REQUIREMENTS.md, B3 and B10.3.1, item 13): the (i) button opens and closes it, the handle
// between them (five dots) sets its width, and while it is closed an 8 pixels wide strip right of the list, in the
// margin, with a tab, opens it. Open or closed and its width are kept under the two keys. Several panes may share
// one button: each opens and closes with it.
// The pane opens outward (the owner, changelist CX; D-024): the window grows to the right by its width, moves left
// when the screen has no room there, and only the rest is taken from the list; closing shrinks the window again and
// never moves it back. The divider keeps the window's width; a change of the window's width goes to the pane.
class InfoPane : public QObject
{
public:
    struct Keys {
        QString open;
        QString width; // in lines of text, so it scales
    };

    // `section` is the part of the window the list and the pane stand in; the strip shows only while it is shown.
    InfoPane(QWidget* section, QWidget* list, QWidget* pane, QToolButton* button, QSettings& settings, Keys keys,
             std::function<int()> firstWidth);

    QSplitter* splitter() const { return m_split; }
    // How much wider the window stands because of an open pane, and whether a pane has widened it.
    static int extraWidth(const QWidget* window);
    static bool widensWindow(const QWidget* window);
    // In a window of pages: the room comes and goes as the section is shown and hidden (Settings).
    void followSection() { m_followsSection = true; }
    // The pane at the width kept for it, when open: another pane on the same button may have set it.
    void showKeptWidth();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void show(bool open);
    // Open at this width outward, as far as the screen allows; again with the pane open it only adjusts.
    void openOutward(int wanted);
    // The window as wide as without the pane, where it stands now.
    void giveBackRoom();
    // The list's width before the pane took any room from it.
    int contentWidth() const;
    // The sizes the window's growth asked for, once the splitter has the width.
    void applyPlan();
    void activateLayouts();
    void keepExtra();
    void refreshExtra();
    // The button set to what the pane already is, without this pane following it.
    void setButton(bool open);
    void placeStrip();
    int width() const;

    QWidget* m_section;
    QSettings& m_settings;
    Keys m_keys;
    std::function<int()> m_firstWidth;
    QToolButton* m_button;
    QWidget* m_pane;
    QSplitter* m_split;
    ClosedPaneStrip* m_strip;
    bool m_quiet = false;          // the button is being set to match the pane
    QScrollArea* m_area = nullptr; // the page the section scrolls in, once it is in the window
    bool m_shown = false;          // opened or closed as it was left, once the list had its width
    bool m_followsSection = false;
    int m_plannedSplit = -1;       // the splitter's width the growth waits for, and the list's width then
    int m_plannedList = 0;
};

} // namespace chrono_ip_scanner
