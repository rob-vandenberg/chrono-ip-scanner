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

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_section.cpp 1.2.96

// --- Version history ----------------------------------------------------
// v1.2.96: watchFields: changed() on every change of a field
// v1.1.64: No left margin either: the window keeps 18 pixels between the sidebar and the section
// v1.0.58: No right margin of its own: the window's margin ends the section
// v1.0.51: hasChanges, for Esc
// v1.0.41: The first row on the top line of the list of sections, the last on its bottom line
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
    // The first row on the top line of the list of sections, the last on its bottom line (the owner, 1 December
    // 2026): no margin of its own on any side; the window keeps the room around it (APPLICATION-REQUIREMENTS.md,
    // section 2.5).
    outer->setContentsMargins(0, 0, 0, 0);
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

QHash<const QWidget*, QVariant> SettingsSection::fieldValues() const
{
    QHash<const QWidget*, QVariant> values;
    for (const QLineEdit* field : findChildren<QLineEdit*>()) {
        values.insert(field, field->text());
    }
    for (const QAbstractButton* button : findChildren<QAbstractButton*>()) {
        if (button->isCheckable()) {
            values.insert(button, button->isChecked());
        }
    }
    for (const QComboBox* box : findChildren<QComboBox*>()) {
        values.insert(box, box->currentIndex());
    }
    // Sliders and spin boxes; a scroll bar only shows where the view stands.
    for (const QAbstractSlider* slider : findChildren<QAbstractSlider*>()) {
        if (qobject_cast<const QScrollBar*>(slider) == nullptr) {
            values.insert(slider, slider->value());
        }
    }
    for (const QAbstractSpinBox* box : findChildren<QAbstractSpinBox*>()) {
        values.insert(box, box->text());
    }
    return values;
}

void SettingsSection::watchFields()
{
    // The same fields fieldValues() compares.
    for (QLineEdit* field : findChildren<QLineEdit*>()) {
        connect(field, &QLineEdit::textChanged, this, &SettingsSection::changed);
    }
    for (QAbstractButton* button : findChildren<QAbstractButton*>()) {
        if (button->isCheckable()) {
            connect(button, &QAbstractButton::toggled, this, &SettingsSection::changed);
        }
    }
    for (QComboBox* box : findChildren<QComboBox*>()) {
        connect(box, &QComboBox::currentIndexChanged, this, &SettingsSection::changed);
    }
    for (QAbstractSlider* slider : findChildren<QAbstractSlider*>()) {
        if (qobject_cast<QScrollBar*>(slider) == nullptr) {
            connect(slider, &QAbstractSlider::valueChanged, this, &SettingsSection::changed);
        }
    }
    // A spin box's text is a line edit of its own, watched above.
}

void SettingsSection::rememberFields()
{
    m_loaded = fieldValues();
}

bool SettingsSection::hasChanges() const
{
    return fieldValues() != m_loaded;
}

} // namespace chrono_ip_scanner
