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

#include "language_switch.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/settings_section_registry.h"
#include "updater.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_general.cpp 1.3.112

// --- Version history ----------------------------------------------------
// v1.3.112: Check for updates measures its width again after a change of language (Q190)
// v1.3.111: The language chosen is shown at once, Cancel puts it back; the texts follow it (changelist BW)
// v1.3.110: Restore Defaults chooses US English by its code (changelist BV)
// v1.2.87: After Apply, Cancel puts back the theme and the scale as they were applied
// v0.0.29: Check for updates: Daily, Weekly, Monthly, Never
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

namespace {

constexpr int marksEvery = 25;
constexpr int pageStep = 50;

const SettingsSectionRegistrar<GeneralSection> registrar(settings_sections::general,
                                                         QT_TRANSLATE_NOOP("SettingsSections", "General"), 100);

} // namespace

GeneralSection::GeneralSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_appearance(context.appearance)
    , m_language(new QComboBox)
    , m_light(new QRadioButton)
    , m_dark(new QRadioButton)
    , m_system(new QRadioButton)
    , m_scale(new QSlider(Qt::Horizontal))
    , m_scaleText(new QLabel)
    , m_updates(new QComboBox)
{
    // Each heading in the language in use, also after it changes.
    const auto heading = [this](const char* text) {
        QLabel* label = addHeading({});
        showTranslated(label, [label, text] { label->setText(tr(text)); });
    };
    heading(QT_TR_NOOP("Language"));
    for (const Appearance::Language& language : Appearance::languages()) {
        m_language->addItem(language.name, language.code);
    }
    auto* languageRow = new QHBoxLayout;
    languageRow->addWidget(m_language);
    languageRow->addStretch(1);
    rows()->addLayout(languageRow);
    addSeparator();

    heading(QT_TR_NOOP("Theme"));
    for (QRadioButton* button : {m_light, m_dark, m_system}) {
        rows()->addWidget(button);
    }
    addSeparator();

    heading(QT_TR_NOOP("UI Scaling"));
    m_scale->setRange(smallestProgramScale, largestProgramScale);
    m_scale->setTickInterval(marksEvery);
    m_scale->setTickPosition(QSlider::TicksAbove);
    m_scale->setSingleStep(programScaleStep);
    m_scale->setPageStep(pageStep);
    auto* scaleRow = new QHBoxLayout;
    scaleRow->addWidget(m_scale, 1);
    scaleRow->addWidget(m_scaleText);
    rows()->addLayout(scaleRow);
    addSeparator();

    // Part A 11.1: how often the program looks on GitHub by itself.
    heading(QT_TR_NOOP("Check for updates"));
    // Measured again when its words change: another language's are wider (the owner, Q190).
    m_updates->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const CheckFrequency each :
         {CheckFrequency::Daily, CheckFrequency::Weekly, CheckFrequency::Monthly, CheckFrequency::Never}) {
        m_updates->addItem({}, static_cast<int>(each));
    }
    showTranslated(this, [this] {
        m_light->setText(tr("Light"));
        m_dark->setText(tr("Dark"));
        m_system->setText(tr("Follow the system"));
        const QString frequencies[] = {tr("Daily"), tr("Weekly"), tr("Monthly"), tr("Never")};
        for (int index = 0; index < m_updates->count(); ++index) {
            m_updates->setItemText(index, frequencies[index]);
        }
        m_scaleText->setText(tr("%1%").arg(m_scale->value()));
    });
    auto* updatesRow = new QHBoxLayout;
    updatesRow->addWidget(m_updates);
    updatesRow->addStretch(1);
    rows()->addLayout(updatesRow);

    // Shown at once, as the theme and the scale are; Cancel puts back the one shown before (the owner, 4 December
    // 2026).
    connect(m_language, &QComboBox::currentIndexChanged, this,
            [this] { m_appearance.setLanguage(m_language->currentData().toString()); });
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
    m_languageBefore = m_appearance.language();
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_appearance.language())));
    showTheme(m_themeBefore);
    m_scale->setValue(m_scaleBefore);
    showScale();
    const int updates =
        m_settings.value(update_settings::frequency, static_cast<int>(update_settings::defaultFrequency)).toInt();
    m_updates->setCurrentIndex(qMax(0, m_updates->findData(updates)));
}

void GeneralSection::apply()
{
    m_appearance.setLanguage(m_language->currentData().toString());
    m_appearance.save();
    m_settings.setValue(update_settings::frequency, m_updates->currentData().toInt());
    // Settings may stay open (Apply): Cancel then puts back what is saved now.
    m_themeBefore = m_appearance.theme();
    m_scaleBefore = m_appearance.scale();
    m_languageBefore = m_appearance.language();
}

void GeneralSection::showDefaults()
{
    m_language->setCurrentIndex(qMax(0, m_language->findData(QStringLiteral("en_US"))));
    showTheme(Theme::System);
    m_scale->setValue(100);
    m_updates->setCurrentIndex(m_updates->findData(static_cast<int>(update_settings::defaultFrequency)));
}

void GeneralSection::revert()
{
    m_appearance.setTheme(m_themeBefore);
    m_appearance.setScale(m_scaleBefore);
    m_appearance.setLanguage(m_languageBefore);
}

} // namespace chrono_ip_scanner
