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

#include "settings/info_pane.h"

#include "settings/pane_splitter.h"
#include "settings/program_scale.h"

#include <QCoreApplication>
#include <QEvent>
#include <QLayout>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QToolButton>

#include <algorithm>

// --- Version ------------------------------------------------------------
// info_pane.cpp 1.5.140

// --- Version history ----------------------------------------------------
// v1.5.140: The pane opens outward: the window grows, moves left or gives up list room (changelist CX)
// v1.2.90: The pane and the (i) button come from the user; several panes on one button
// v1.1.66: Initial release, as the pane of Profiles, Services works

namespace chrono_ip_scanner {

namespace {

constexpr int stripWidth = 8; // pixels at 100%: the closed pane's strip (the owner's mockup)
// Kept on the window, which several panes may share (the main window's two tabs).
const char* const widenedProperty = "chronoDetailsWidened"; // a pane is open on it
const char* const extraProperty = "chronoDetailsExtra";     // pixels it is wider than without the pane
const char* const inwardProperty = "chronoDetailsInward";   // pixels the pane took from the list for want of room

} // namespace

int InfoPane::extraWidth(const QWidget* window)
{
    return window->property(widenedProperty).toBool() ? window->property(extraProperty).toInt() : 0;
}

bool InfoPane::widensWindow(const QWidget* window)
{
    return window->property(widenedProperty).toBool();
}

InfoPane::InfoPane(QWidget* section, QWidget* list, QWidget* pane, QToolButton* button, QSettings& settings,
                   Keys keys, std::function<int()> firstWidth)
    : QObject(section)
    , m_section(section)
    , m_settings(settings)
    , m_keys(std::move(keys))
    , m_firstWidth(std::move(firstWidth))
    , m_button(button)
    , m_pane(pane)
    , m_split(new PaneSplitter)
    , m_strip(new ClosedPaneStrip(section))
{
    m_button->setCheckable(true);
    m_button->setChecked(m_settings.value(m_keys.open, false).toBool());
    if (m_pane->minimumWidth() == 0) {
        m_pane->setMinimumWidth(section->fontMetrics().averageCharWidth() * 14);
    }
    m_pane->setVisible(m_button->isChecked());
    m_split->addWidget(list);
    m_split->addWidget(m_pane);
    m_split->setCollapsible(0, false);
    // A wider or narrower window goes to the pane; with the pane closed the list is all there is (the owner, CX).
    m_split->setStretchFactor(0, 0);
    m_split->setStretchFactor(1, 1);
    m_split->installEventFilter(this);
    m_split->handle(1)->installEventFilter(this);
    section->installEventFilter(this);
    connect(m_button, &QToolButton::toggled, this, [this](bool open) {
        if (!m_quiet) {
            show(open);
        }
    });
    connect(m_strip, &ClosedPaneStrip::clicked, this, [this] { m_button->setChecked(true); });
    // Dragged outward from the strip: the pane opens to where the mouse is, the window growing with it.
    connect(m_strip, &ClosedPaneStrip::dragged, this, [this](int globalX) {
        // From the content's own right edge, which stays where it is while the pane grows.
        const int right = m_split->mapToGlobal(QPoint(contentWidth(), 0)).x();
        openOutward(globalX - right - m_split->handleWidth());
        setButton(true);
        placeStrip();
    });
    connect(m_strip, &ClosedPaneStrip::dragEnded, this, [this] {
        m_settings.setValue(m_keys.width, double(m_split->sizes().value(1)) / m_section->fontMetrics().height());
        m_settings.setValue(m_keys.open, true);
        placeStrip();
    });
    // Dragged shut past its least width: closed, as the button says; dragged wider or narrower: kept.
    connect(m_split, &QSplitter::splitterMoved, this, [this] {
        keepExtra();
        const int width = m_split->sizes().value(1);
        if (width > 0) {
            m_settings.setValue(m_keys.width, double(width) / m_section->fontMetrics().height());
        }
        if (m_button->isChecked() != (width > 0)) {
            setButton(width > 0);
            m_settings.setValue(m_keys.open, width > 0);
        }
    });
}

void InfoPane::setButton(bool open)
{
    // The other panes on the button follow it; this one already is as the mouse left it.
    m_quiet = true;
    m_button->setChecked(open);
    m_quiet = false;
}

void InfoPane::showKeptWidth()
{
    // Another tab of the same window: the window is already as wide as it needs, the pane only takes its width.
    if (m_button->isChecked() && m_split->width() > 0) {
        m_pane->show();
        const int pane = std::clamp(width(), m_pane->minimumWidth(), std::max(m_pane->minimumWidth(), m_pane->maximumWidth()));
        m_split->setSizes({std::max(0, m_split->width() - m_split->handleWidth() - pane), pane});
        placeStrip();
    }
}

int InfoPane::width() const
{
    // Its width in lines of text, so it grows with the program's scale.
    const double lines = m_settings.value(m_keys.width, 0.0).toDouble();
    return lines > 0 ? qRound(lines * m_section->fontMetrics().height()) : m_firstWidth();
}

void InfoPane::show(bool open)
{
    // Closed, the pane is hidden with its handle, so the list runs to the edge.
    if (open) {
        openOutward(width());
    } else {
        refreshExtra();
        m_pane->hide();
        if (m_section->isVisibleTo(m_section->window())) {
            giveBackRoom();
        }
    }
    m_settings.setValue(m_keys.open, open);
    placeStrip();
}

int InfoPane::contentWidth() const
{
    const QWidget* window = m_section->window();
    if (!m_pane->isVisible()) {
        return m_split->width();
    }
    return m_split->sizes().value(0) + (widensWindow(window) ? window->property(inwardProperty).toInt() : 0);
}

void InfoPane::openOutward(int wanted)
{
    QWidget* window = m_section->window();
    // A tab not in view: the window is widened by the tab that is; this pane takes its width when its tab shows.
    if (window != m_section && !m_section->isVisibleTo(window)) {
        m_pane->show();
        return;
    }
    activateLayouts();
    const int handle = m_split->handleWidth();
    const int content = contentWidth();
    // At least its least width, at most half the list as it is without the pane (the owner, Q271).
    const int least = m_pane->minimumWidth();
    const int most = std::max(least, content / 2);
    const int pane = std::clamp(wanted, least, most);
    m_pane->setMaximumWidth(most);
    const int base = window->width() - extraWidth(window);
    int grow = pane + handle;
    if (window == m_section || window->isMaximized() || window->isFullScreen() || window->screen() == nullptr) {
        grow = 0;
    } else {
        // To the right as far as the screen has room; then the whole window moves left; only then the list gives.
        const QRect frame = window->frameGeometry();
        const int frameWidth = frame.width() - window->width();
        const QRect room = window->screen()->availableGeometry();
        grow = std::clamp(grow, 0, std::max(0, room.width() - frameWidth - base));
        const int right = frame.left() + frameWidth + base + grow - 1;
        if (right > room.right()) {
            window->move(window->pos() - QPoint(std::min(right - room.right(), frame.left() - room.left()), 0));
        }
    }
    const int inward = pane + handle - grow;
    window->setProperty(widenedProperty, true);
    window->setProperty(inwardProperty, inward);
    window->setProperty(extraProperty, grow);
    m_pane->show();
    // The splitter shows the pane's handle when it handles its layout request: now, before the sizes are given.
    QCoreApplication::sendPostedEvents(m_split, QEvent::LayoutRequest);
    m_plannedList = std::max(0, content - inward);
    m_plannedSplit = content + grow;
    if (window->width() != base + grow) {
        window->resize(base + grow, window->height());
    }
    applyPlan();
}

void InfoPane::activateLayouts()
{
    // The layouts from the window down to the splitter, so that it has its width now.
    QList<QLayout*> layouts;
    for (QWidget* up = m_split->parentWidget(); up != nullptr; up = up->parentWidget()) {
        if (up->layout() != nullptr) {
            layouts.prepend(up->layout());
        }
        if (up->isWindow()) {
            break;
        }
    }
    for (QLayout* layout : std::as_const(layouts)) {
        layout->activate();
    }
}

void InfoPane::applyPlan()
{
    if (m_plannedSplit < 0) {
        return;
    }
    activateLayouts();
    if (m_split->width() != m_plannedSplit) {
        return; // the window system has not given the size yet: the splitter's resize brings it here again
    }
    const int pane = m_split->width() - m_split->handleWidth() - m_plannedList;
    m_plannedSplit = -1;
    m_split->setSizes({m_plannedList, std::max(0, pane)});
    keepExtra();
}

void InfoPane::refreshExtra()
{
    // The pane's width as the splitter has it now, also while the section is being hidden.
    QWidget* window = m_section->window();
    if (m_pane->isHidden() || !widensWindow(window) || m_plannedSplit >= 0) {
        return;
    }
    window->setProperty(extraProperty, std::max(0, m_split->sizes().value(1) + m_split->handleWidth()
                                                       - window->property(inwardProperty).toInt()));
}

void InfoPane::keepExtra()
{
    // Open and in view: the window is wider by the pane and its handle, less what the list gave up.
    QWidget* window = m_section->window();
    if (!m_pane->isVisible() || !widensWindow(window) || !m_section->isVisible() || m_plannedSplit >= 0) {
        return;
    }
    const int pane = m_split->sizes().value(1);
    window->setProperty(extraProperty,
                        std::max(0, pane + m_split->handleWidth() - window->property(inwardProperty).toInt()));
    if (pane > 0) {
        m_settings.setValue(m_keys.width, double(pane) / m_section->fontMetrics().height());
    }
}

void InfoPane::giveBackRoom()
{
    // Narrower by what the pane added, where the window stands now: it never moves back (the owner, Q270).
    QWidget* window = m_section->window();
    m_plannedSplit = -1;
    if (!widensWindow(window)) {
        return;
    }
    const int extra = extraWidth(window);
    window->setProperty(widenedProperty, false);
    window->setProperty(extraProperty, 0);
    window->setProperty(inwardProperty, 0);
    if (extra > 0 && !window->isMaximized() && !window->isFullScreen()) {
        window->resize(window->width() - extra, window->height());
    }
}

void InfoPane::placeStrip()
{
    // In the window's margin right of the list, as tall as the list's part in view; only while the pane is closed
    // and the section is shown. A drag from the strip keeps it until the mouse is let go.
    QWidget* host = m_section->window();
    if (host == m_section) {
        m_strip->hide();
        return;
    }
    if (m_strip->parentWidget() != host) {
        m_strip->setParent(host);
        for (QWidget* up = m_section->parentWidget(); up != nullptr; up = up->parentWidget()) {
            if (auto* area = qobject_cast<QScrollArea*>(up)) {
                m_area = area;
                connect(area->verticalScrollBar(), &QScrollBar::valueChanged, this, &InfoPane::placeStrip);
                break;
            }
        }
    }
    // Held by the mouse it stays where the drag began, however the list and the window change under it.
    if (m_strip->isDragging()) {
        m_strip->setVisible(true);
        m_strip->raise();
        return;
    }
    const bool closed = !m_pane->isVisible() || m_split->sizes().value(1) == 0;
    const QRect list(m_split->mapTo(host, QPoint(0, 0)), m_split->size());
    QRect strip(list.right() + 1, list.top(), scaledSize(stripWidth), list.height());
    if (m_area != nullptr) {
        strip.moveLeft(m_area->mapTo(host, QPoint(m_area->width(), 0)).x());
        const QRect view(m_area->viewport()->mapTo(host, QPoint(0, 0)), m_area->viewport()->size());
        strip.setTop(std::max(strip.top(), view.top()));
        strip.setBottom(std::min(strip.bottom(), view.bottom()));
    }
    m_strip->setGeometry(strip);
    m_strip->setVisible(closed && m_section->isVisible() && strip.height() > 0);
    m_strip->raise();
}

bool InfoPane::eventFilter(QObject* watched, QEvent* event)
{
    // Open or closed as it was left, once the list has its width.
    if (watched == m_split && event->type() == QEvent::Resize && !m_shown && m_split->width() > 0) {
        m_shown = true;
        if (m_button->isChecked()) {
            openOutward(width());
        } else {
            m_pane->hide();
        }
    } else if (watched == m_split && event->type() == QEvent::Resize) {
        // After the splitter has shared out its new width itself.
        QMetaObject::invokeMethod(this, [this] {
            applyPlan();
            keepExtra();
        }, Qt::QueuedConnection);
    }
    // A section of Settings: arriving on it with the pane open widens the window, leaving it narrows it again.
    if (m_followsSection && watched == m_section && !event->spontaneous()) {
        if (event->type() == QEvent::Hide && !m_pane->isHidden()) {
            refreshExtra();
            giveBackRoom();
            m_pane->hide();
        } else if (event->type() == QEvent::Show && m_shown && m_button->isChecked()) {
            QMetaObject::invokeMethod(this, [this] {
                if (m_section->isVisible() && m_button->isChecked()) {
                    openOutward(width());
                    placeStrip();
                }
            }, Qt::QueuedConnection);
        }
    }
    if ((watched == m_split && (event->type() == QEvent::Resize || event->type() == QEvent::Move))
        || (watched == m_section && (event->type() == QEvent::Show || event->type() == QEvent::Hide))) {
        placeStrip();
    }
    // The handle let go with the pane dragged shut: the pane and its handle out of the way, the strip in their place.
    if (watched == m_split->handle(1) && event->type() == QEvent::MouseButtonRelease && m_split->sizes().value(1) == 0) {
        QMetaObject::invokeMethod(this, [this] {
            m_pane->hide();
            giveBackRoom();
            placeStrip();
        }, Qt::QueuedConnection);
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_ip_scanner
