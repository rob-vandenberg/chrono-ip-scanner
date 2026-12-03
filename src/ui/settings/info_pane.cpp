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

#include <QEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QToolButton>

#include <algorithm>

// --- Version ------------------------------------------------------------
// info_pane.cpp 1.2.90

// --- Version history ----------------------------------------------------
// v1.2.90: The pane and the (i) button come from the user; several panes on one button
// v1.1.66: Initial release, as the pane of Profiles, Services works

namespace chrono_ip_scanner {

namespace {

constexpr int stripWidth = 8; // pixels at 100%: the closed pane's strip (the owner's mockup)

} // namespace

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
    m_split->setStretchFactor(0, 1);
    m_split->setStretchFactor(1, 0);
    m_split->installEventFilter(this);
    m_split->handle(1)->installEventFilter(this);
    section->installEventFilter(this);
    connect(m_button, &QToolButton::toggled, this, [this](bool open) {
        if (!m_quiet) {
            show(open);
        }
    });
    connect(m_strip, &ClosedPaneStrip::clicked, this, [this] { m_button->setChecked(true); });
    connect(m_strip, &ClosedPaneStrip::dragged, this, [this](int globalX) {
        const int right = m_split->mapToGlobal(QPoint(m_split->width(), 0)).x();
        const int width = std::clamp(right - globalX, m_pane->minimumWidth(), m_split->width() / 2);
        m_pane->show();
        m_split->setSizes({m_split->width() - width, width});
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
    if (m_button->isChecked() && m_split->width() > 0) {
        show(true);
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
    m_pane->setVisible(open);
    if (open) {
        const int total = m_split->width();
        const int width = std::min(this->width(), total / 2);
        m_split->setSizes({total - width, width});
    }
    m_settings.setValue(m_keys.open, open);
    placeStrip();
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
    const bool closed = !m_pane->isVisible() || m_split->sizes().value(1) == 0 || m_strip->isDragging();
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
        show(m_button->isChecked());
    }
    if ((watched == m_split && (event->type() == QEvent::Resize || event->type() == QEvent::Move))
        || (watched == m_section && (event->type() == QEvent::Show || event->type() == QEvent::Hide))) {
        placeStrip();
    }
    // The handle let go with the pane dragged shut: the pane and its handle out of the way, the strip in their place.
    if (watched == m_split->handle(1) && event->type() == QEvent::MouseButtonRelease && m_split->sizes().value(1) == 0) {
        QMetaObject::invokeMethod(this, [this] {
            m_pane->hide();
            placeStrip();
        }, Qt::QueuedConnection);
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_ip_scanner
