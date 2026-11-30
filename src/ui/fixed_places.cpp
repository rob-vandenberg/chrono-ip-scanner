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

#include "fixed_places.h"

#include "settings/program_scale.h"

#include <QEvent>
#include <QPainter>

// --- Version ------------------------------------------------------------
// fixed_places.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

double referenceFactorFor(const QFont& desktopFont)
{
    if (desktopFont.pointSizeF() > 0) {
        return desktopFont.pointSizeF() / referenceTextPoints;
    }
    // A font given in pixels: 7.5 points are 10 pixels at the standard 96 dots per inch.
    return desktopFont.pixelSize() > 0 ? desktopFont.pixelSize() / 10.0 : 1.0;
}

double referenceFactor()
{
    return referenceFactorFor(programFontAtFullSize());
}

int placedSize(double atReference)
{
    return scaledSize(atReference * referenceFactor());
}

FixedPlaces::FixedPlaces(QWidget* area, int top)
    : QObject(area)
    , m_area(area)
    , m_top(top)
{
    whenScaled(this, [this] { apply(); });
    // A part whose size is its own gets a new one after a new font or style, which Qt announces with a layout
    // request to the area; only then do the parts measure themselves right.
    area->installEventFilter(this);
}

bool FixedPlaces::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_area && event->type() == QEvent::LayoutRequest) {
        apply();
    }
    return QObject::eventFilter(watched, event);
}

void FixedPlaces::place(QWidget* widget, int x, int y, int width, int height)
{
    widget->setParent(m_area);
    m_places.append({.widget = widget, .atFullSize = QRect(x, y - m_top, width, height), .centred = false});
    applyOne(m_places.constLast());
}

void FixedPlaces::centre(QWidget* widget, int x, int middle, int width)
{
    widget->setParent(m_area);
    m_places.append({.widget = widget, .atFullSize = QRect(x, middle - m_top, width, 0), .centred = true});
    applyOne(m_places.constLast());
}

void FixedPlaces::apply()
{
    for (const Place& place : std::as_const(m_places)) {
        applyOne(place);
    }
}

void FixedPlaces::applyOne(const Place& place)
{
    if (place.widget.isNull()) {
        return;
    }
    const QSize own = place.widget->sizeHint();
    const QRect& at = place.atFullSize;
    const int width = at.width() > 0 ? placedSize(at.width()) : own.width();
    const int height = at.height() > 0 ? placedSize(at.height()) : own.height();
    const int y = place.centred ? placedSize(at.y()) - height / 2 : placedSize(at.y());
    place.widget->setGeometry(placedSize(at.x()), y, width, height);
}

FlatLine::FlatLine(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void FlatLine::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Mid));
}

} // namespace chrono_ip_scanner
