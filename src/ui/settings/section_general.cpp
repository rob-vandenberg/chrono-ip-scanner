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


#include "settings/section_general.h"

#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/settings_section_registry.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_general.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

namespace {

constexpr int marksEvery = 25;
constexpr int pageStep = 50;

const SettingsSectionRegistrar<GeneralSection> registrar(settings_sections::general,
                                                         QT_TRANSLATE_NOOP("SettingsSections", "General"), 100);

} // namespace

GeneralSection::GeneralSection(const SettingsContext& context)
    : m_appearance(context.appearance)
    , m_language(new QComboBox)
    , m_light(new QRadioButton(tr("Light")))
    , m_dark(new QRadioButton(tr("Dark")))
    , m_system(new QRadioButton(tr("Follow the system")))
    , m_scale(new QSlider(Qt::Horizontal))
    , m_scaleText(new QLabel)
{
    addHeading(tr("Language"));
    for (const Appearance::Language& language : Appearance::languages()) {
        m_language->addItem(language.name, language.code);
    }
    auto* languageRow = new QHBoxLayout;
    languageRow->addWidget(m_language);
    languageRow->addStretch(1);
    rows()->addLayout(languageRow);
    addSeparator();

    addHeading(tr("Theme"));
    for (QRadioButton* button : {m_light, m_dark, m_system}) {
        rows()->addWidget(button);
    }
    addSeparator();

    addHeading(tr("UI Scaling"));
    m_scale->setRange(smallestProgramScale, largestProgramScale);
    m_scale->setTickInterval(marksEvery);
    m_scale->setTickPosition(QSlider::TicksAbove);
    m_scale->setSingleStep(programScaleStep);
    m_scale->setPageStep(pageStep);
    auto* scaleRow = new QHBoxLayout;
    scaleRow->addWidget(m_scale, 1);
    scaleRow->addWidget(m_scaleText);
    rows()->addLayout(scaleRow);

    connect(m_light, &QRadioButton::clicked, this, [this] { m_appearance.setTheme(Theme::Light); });
    connect(m_dark, &QRadioButton::clicked, this, [this] { m_appearance.setTheme(Theme::Dark); });
    connect(m_system, &QRadioButton::clicked, this, [this] { m_appearance.setTheme(Theme::System); });
    connect(m_scale, &QSlider::valueChanged, this, &GeneralSection::showScale);
    // While it is dragged nothing is scaled: the slider would move away from under the pointer.
    connect(m_scale, &QSlider::sliderReleased, this, [this] { m_appearance.setScale(m_scale->value()); });
}

void GeneralSection::showScale()
{
    if (const int valid = validProgramScale(m_scale->value()); valid != m_scale->value()) {
        m_scale->setValue(valid);
        return;
    }
    m_scaleText->setText(tr("%1%").arg(m_scale->value()));
    if (!m_scale->isSliderDown()) {
        m_appearance.setScale(m_scale->value());
    }
}

void GeneralSection::showTheme(Theme theme)
{
    (theme == Theme::Light ? m_light : theme == Theme::Dark ? m_dark : m_system)->setChecked(true);
    m_appearance.setTheme(theme);
}

void GeneralSection::load()
{
    m_themeBefore = m_appearance.theme();
    m_scaleBefore = m_appearance.scale();
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_appearance.language())));
    showTheme(m_themeBefore);
    m_scale->setValue(m_scaleBefore);
    showScale();
}

void GeneralSection::apply()
{
    m_appearance.setLanguage(m_language->currentData().toString());
    m_appearance.save();
}

void GeneralSection::showDefaults()
{
    m_language->setCurrentIndex(0);
    showTheme(Theme::System);
    m_scale->setValue(100);
}

void GeneralSection::revert()
{
    m_appearance.setTheme(m_themeBefore);
    m_appearance.setScale(m_scaleBefore);
}

} // namespace chrono_ip_scanner
