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
#include <QSize>
#include <QString>

// --- Version ------------------------------------------------------------
// window_place.h 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: takeOverGeometry (changelist DF)
// v1.1.66: Initial release

class QSettings;
class QWidget;

namespace chrono_ip_scanner {

// A window keeps its size and position (APPLICATION-REQUIREMENTS.md, section 2.2): it opens where it was left; the
// first time at `first` and centred on the main window. `first` and `smallest` are at 100%, the title bar included,
// and scale; an empty one is the window's own.
class WindowPlace : public QObject
{
public:
    WindowPlace(QWidget* window, QSettings& settings, const QString& key, QSize first = {}, QSize smallest = {});

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void place();
    QWidget* m_window;
    QSettings& m_settings;
    QString m_key;
    QSize m_first;
    QSize m_smallest;
    bool m_placed = false;
};

// A size and place kept the old way, as Qt's geometry in screen pixels under `oldKey`, becomes the size at 100% and the
// place a WindowPlace with `key` reads; the old value is removed. Nothing happens when there is none.
void takeOverGeometry(QWidget* window, QSettings& settings, const QString& oldKey, const QString& key);

// The size of the title bar and the frame around the window, now that it shows; nothing before.
QSize frameAround(const QWidget* window);

} // namespace chrono_ip_scanner
