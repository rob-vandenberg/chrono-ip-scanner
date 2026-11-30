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


#include "settings/settings_section.h"

#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"

#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_section.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

namespace {

// Keeps its own size when the program's font changes.
class HeadingLabel : public QLabel
{
public:
    explicit HeadingLabel(const QString& text)
        : QLabel(text)
    {
        whenScaled(this, [this] { enlarge(); });
    }


private:
    void enlarge()
    {
        QFont font = programFontAtFullSize();
        font.setBold(true);
        font.setPointSizeF(font.pointSizeF() * 1.15);
        setFont(scaledFont(font));
    }
};

} // namespace

SettingsSection::SettingsSection(QWidget* parent)
    : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    m_rows = new QVBoxLayout;
    outer->addLayout(m_rows);
    outer->addStretch(1);
}

QLabel* SettingsSection::addHeading(const QString& text)
{
    auto* heading = new HeadingLabel(text);
    m_rows->addWidget(heading);
    return heading;
}

void SettingsSection::fillHeight()
{
    auto* outer = static_cast<QVBoxLayout*>(layout());
    outer->setStretch(0, 1);
    outer->setStretch(1, 0);
}

void SettingsSection::addSeparator()
{
    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    addScaledSpacing(m_rows, QFontMetrics(programFontAtFullSize()).height() / 2);
    m_rows->addWidget(line);
    addScaledSpacing(m_rows, QFontMetrics(programFontAtFullSize()).height() / 2);
}

void SettingsSection::addIndented(QWidget* widget)
{
    auto* row = new QHBoxLayout;
    addScaledSpacing(row, QFontMetrics(programFontAtFullSize()).height() * 3 / 2);
    row->addWidget(widget);
    m_rows->addLayout(row);
}

} // namespace chrono_ip_scanner
