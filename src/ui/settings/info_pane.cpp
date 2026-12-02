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
#include "settings/round_button.h"

#include <QEvent>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalBlocker>

#include <algorithm>

// --- Version ------------------------------------------------------------
// info_pane.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: Initial release, as the pane of Profiles, Services works

namespace chrono_ip_scanner {

namespace {

constexpr int stripWidth = 8; // pixels at 100%: the closed pane's strip (the owner's mockup)
constexpr int firstLetters = 34; // the pane's first width, in letters

} // namespace

InfoPane::InfoPane(QWidget* section, QWidget* list, QSettings& settings, const QString& key, bool openAtFirst)
    : QObject(section)
    , m_section(section)
    , m_settings(settings)
    , m_openKey(key + QStringLiteral("-open"))
    , m_widthKey(key + QStringLiteral("-width"))
    , m_button(new RoundButton)
    , m_text(new QLabel)
    , m_pane(new QScrollArea)
    , m_split(new PaneSplitter)
    , m_strip(new ClosedPaneStrip(section))
{
    m_button->setObjectName(QStringLiteral("info"));
    m_button->setCheckable(true);
    m_button->setAutoRaise(true);
    m_button->setToolTip(QObject::tr("Details"));
    m_button->setChecked(m_settings.value(m_openKey, openAtFirst).toBool());
    m_text->setObjectName(QStringLiteral("details"));
    m_text->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_text->setWordWrap(true);
    m_text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_text->setMargin(section->fontMetrics().averageCharWidth());
    m_pane->setWidget(m_text);
    m_pane->setWidgetResizable(true);
    m_pane->setMinimumWidth(section->fontMetrics().averageCharWidth() * 14);
    m_split->addWidget(list);
    m_split->addWidget(m_pane);
    m_split->setCollapsible(0, false);
    m_split->setStretchFactor(0, 1);
    m_split->setStretchFactor(1, 0);
    m_split->installEventFilter(this);
    m_split->handle(1)->installEventFilter(this);
    section->installEventFilter(this);
    connect(m_button, &QToolButton::toggled, this, &InfoPane::show);
    connect(m_strip, &ClosedPaneStrip::clicked, this, [this] { m_button->setChecked(true); });
    connect(m_strip, &ClosedPaneStrip::dragged, this, [this](int globalX) {
        const int right = m_split->mapToGlobal(QPoint(m_split->width(), 0)).x();
        const int width = std::clamp(right - globalX, m_pane->minimumWidth(), m_split->width() / 2);
        m_pane->show();
        m_split->setSizes({m_split->width() - width, width});
        if (!m_button->isChecked()) {
            const QSignalBlocker quiet(m_button);
            m_button->setChecked(true);
        }
        placeStrip();
    });
    connect(m_strip, &ClosedPaneStrip::dragEnded, this, [this] {
        m_settings.setValue(m_widthKey, double(m_split->sizes().value(1)) / m_section->fontMetrics().height());
        m_settings.setValue(m_openKey, true);
        placeStrip();
    });
    // Dragged shut past its least width: closed, as the button says; dragged wider or narrower: kept.
    connect(m_split, &QSplitter::splitterMoved, this, [this] {
        const int width = m_split->sizes().value(1);
        if (width > 0) {
            m_settings.setValue(m_widthKey, double(width) / m_section->fontMetrics().height());
        }
        if (m_button->isChecked() != (width > 0)) {
            const QSignalBlocker quiet(m_button);
            m_button->setChecked(width > 0);
            m_settings.setValue(m_openKey, width > 0);
        }
    });
}

int InfoPane::width() const
{
    // Its width in lines of text, so it grows with the program's scale.
    const double lines = m_settings.value(m_widthKey, 0.0).toDouble();
    const int first = m_section->fontMetrics().averageCharWidth() * firstLetters;
    return lines > 0 ? qRound(lines * m_section->fontMetrics().height()) : first;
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
    m_settings.setValue(m_openKey, open);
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
