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

#include <QFont>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QWidget>

// --- Version ------------------------------------------------------------
// fixed_places.h 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

// The reference software's windows are measured for text of 7.5 points of ours; at 100% the program's text is the
// desktop's own, so every place grows by the desktop's text against 7.5 points (11 points: 1.47).
inline constexpr double referenceTextPoints = 7.5;
double referenceFactorFor(const QFont& desktopFont);
double referenceFactor();
// A size of the reference software's, in pixels of the program at its scaling.
int placedSize(double atReference);

// Puts widgets where the reference software has them, in its pixels at 100%, and again whenever the program is
// scaled: the windows are a carbon copy of its windows (Chrono Rename's D-023).
class FixedPlaces : public QObject
{
public:
    // The places are in the pixels of area, moved up by top: a part of a window gives the window's own places.
    explicit FixedPlaces(QWidget* area, int top = 0);

    // At x, y; a width or a height of 0 is the widget's own.
    void place(QWidget* widget, int x, int y, int width, int height);
    // Its own height, its middle on the line middle; a width of 0 is its own.
    void centre(QWidget* widget, int x, int middle, int width = 0);
    void apply();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Place
    {
        QPointer<QWidget> widget;
        QRect atFullSize;
        bool centred = false;
    };
    void applyOne(const Place& place);

    QWidget* m_area;
    int m_top;
    QList<Place> m_places;
};

// A line of one pixel, in the colour of the frames.
class FlatLine : public QWidget
{
public:
    explicit FlatLine(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

} // namespace chrono_ip_scanner
