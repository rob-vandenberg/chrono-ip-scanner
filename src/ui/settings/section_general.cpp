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
#include "c_message_box.h"

#include "language_switch.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "settings/section_scanning.h"
#include "settings/settings_section_registry.h"
#include "updater.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QResizeEvent>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_general.cpp 1.5.155

// --- Version history ----------------------------------------------------
// v1.5.155: Check Now's answer asks for the height it needs at its real width: no taller window, no scroll bar
// v1.5.154: Page Up and Page Down no longer move the slider (changelist DL)
// v1.5.153: The Check Now answer lasts only while Settings is open (changelist DK)
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.5.135: Alternating background color in tables (changelist CS)
// v1.5.132: No line under the language in use (changelist CP)
// v1.5.131: UI scaling; Quarterly; the dropdown 30% wider; Check Now; 5% page steps; 20 languages; the computer's
//           language as default; Factory reset: Delete All Settings, Reset or Cancel, then the restart (changelist CO)
// v1.3.114: The heading "Factory reset" above Delete stored data (changelist BY)
// v1.3.113: Alternate background color below the theme; Delete stored data last (changelist BX)
// v1.3.112: Check for updates measures its width again after a change of language (Q190)
// v1.3.111: The language chosen is shown at once, Cancel puts it back; the texts follow it (changelist BW)
// v1.3.110: Restore Defaults chooses US English by its code (changelist BV)
// v1.2.87: After Apply, Cancel puts back the theme and the scale as they were applied
// v0.0.29: Check for updates: Daily, Weekly, Monthly, Never
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

namespace {

constexpr int marksEvery = 25;
constexpr int languageRows = 20;
constexpr double updatesWider = 1.3;

const SettingsSectionRegistrar<GeneralSection> registrar(settings_sections::general,
                                                         QT_TRANSLATE_NOOP("SettingsSections", "General"), 100);

// The answer of Check Now: it wraps when it is long, and asks for the height its text needs at the width it really
// has. Qt's own measure of a wrapping text guesses a narrower width, and takes its smallest height at its narrowest,
// one word on each line: General asked for more height than it needs, the window grew and its scroll bar showed.
class AnswerLabel : public QLabel
{
public:
    bool hasHeightForWidth() const override { return false; }
    QSize sizeHint() const override { return atRealWidth(QLabel::sizeHint()); }
    QSize minimumSizeHint() const override { return atRealWidth(QLabel::minimumSizeHint()); }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QLabel::resizeEvent(event);
        if (event->size().width() != event->oldSize().width()) {
            updateGeometry();
        }
    }

private:
    [[nodiscard]] QSize atRealWidth(QSize size) const
    {
        if (!text().isEmpty()) {
            size.setHeight(QLabel::heightForWidth(width()));
        }
        return size;
    }
};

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
    , m_checkNow(new QPushButton)
    , m_updateAnswer(new AnswerLabel)
    , m_updater(context.updater)
    , m_alternateRows(new QCheckBox)
{
    // Each heading in the language in use, also after it changes.
    const auto heading = [this](const char* text) {
        QLabel* label = addHeading({});
        showTranslated(label, [label, text] { label->setText(tr(text)); });
    };
    heading(QT_TR_NOOP("Language"));
    // Filled by load(): the language in use first.
    // 20 languages before a scroll bar (section 8.1 item 4).
    m_language->setMaxVisibleItems(languageRows);
    auto* languageRow = new QHBoxLayout;
    languageRow->addWidget(m_language);
    languageRow->addStretch(1);
    rows()->addLayout(languageRow);
    addSeparator();

    heading(QT_TR_NOOP("Theme"));
    for (QRadioButton* button : {m_light, m_dark, m_system}) {
        rows()->addWidget(button);
    }
    // Right below the theme (the owner, changelist BX).
    rows()->addWidget(m_alternateRows);
    addSeparator();

    heading(QT_TR_NOOP("UI scaling"));
    m_scale->setRange(smallestProgramScale, largestProgramScale);
    m_scale->setTickInterval(marksEvery);
    m_scale->setTickPosition(QSlider::TicksAbove);
    m_scale->setSingleStep(programScaleStep);
    // A click beside the handle moves one step of 5% too. Page Up and Page Down never reach the slider: they open the
    // previous and next section of Settings (changelist DL).
    m_scale->setPageStep(programScaleStep);
    auto* scaleRow = new QHBoxLayout;
    scaleRow->addWidget(m_scale, 1);
    scaleRow->addWidget(m_scaleText);
    rows()->addLayout(scaleRow);
    addSeparator();

    // Part A 11.1: how often the program looks on GitHub by itself.
    heading(QT_TR_NOOP("Check for updates"));
    auto* erase = new QPushButton; // Delete All Settings, placed last below
    m_updates->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const CheckFrequency each : {CheckFrequency::Daily, CheckFrequency::Weekly, CheckFrequency::Monthly,
                                      CheckFrequency::Quarterly, CheckFrequency::Never}) {
        m_updates->addItem({}, static_cast<int>(each));
    }
    showTranslated(this, [this, erase] {
        m_alternateRows->setText(tr("Alternating background color in tables"));
        erase->setText(tr("Delete All Settings"));
        m_checkNow->setText(tr("Check Now"));
        m_light->setText(tr("Light"));
        m_dark->setText(tr("Dark"));
        m_system->setText(tr("Follow the system"));
        const QString frequencies[] = {tr("Daily"), tr("Weekly"), tr("Monthly"), tr("Quarterly"), tr("Never")};
        for (int index = 0; index < m_updates->count(); ++index) {
            m_updates->setItemText(index, frequencies[index]);
        }
        m_scaleText->setText(tr("%1%").arg(m_scale->value()));
        // Measured again when its words change: another language's are wider (the owner, Q190).
        fitUpdates();
        showUpdateAnswer();
    });
    // And again at every scale, once the new font is in use.
    whenScaled(m_updates, [this] { QMetaObject::invokeMethod(this, &GeneralSection::fitUpdates, Qt::QueuedConnection); });
    // Check Now to the right of the dropdown, its answer to the right of it, wrapping when long (section 11.1).
    m_updateAnswer->setWordWrap(true);
    auto* updatesRow = new QHBoxLayout;
    updatesRow->addWidget(m_updates);
    updatesRow->addWidget(m_checkNow);
    updatesRow->addWidget(m_updateAnswer, 1);
    rows()->addLayout(updatesRow);
    if (m_updater != nullptr) {
        connect(m_checkNow, &QPushButton::clicked, this, [this] {
            m_answerAsked = true;
            m_updater->checkNow();
        });
        connect(m_updater, &Updater::stateChanged, this, &GeneralSection::showUpdateAnswer);
    }
    // Last in the section (the owner, Q193).
    addSeparator();
    // A heading of its own, as the other parts of General (the owner's mockup, changelist BY).
    heading(QT_TR_NOOP("Factory reset"));
    connect(erase, &QPushButton::clicked, this, &GeneralSection::askFactoryReset);
    auto* eraseRow = new QHBoxLayout;
    eraseRow->addWidget(erase);
    eraseRow->addStretch(1);
    rows()->addLayout(eraseRow);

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

void GeneralSection::showLanguages()
{
    // The language in use when Settings opens stands at the top, then the others in the order of their own names,
    // without a line between (application-requirements.md, section 8.1 item 3); the list keeps this order while
    // languages are tried.
    const QSignalBlocker quiet(m_language);
    m_language->clear();
    const QList<Appearance::Language> languages = Appearance::languages();
    for (const Appearance::Language& language : languages) {
        if (language.code == m_languageBefore) {
            m_language->addItem(language.name, language.code);
        }
    }
    for (const Appearance::Language& language : languages) {
        if (language.code != m_languageBefore) {
            m_language->addItem(language.name, language.code);
        }
    }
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
    showLanguages();
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_appearance.language())));
    showTheme(m_themeBefore);
    m_scale->setValue(m_scaleBefore);
    showScale();
    const int updates =
        m_settings.value(update_settings::frequency, static_cast<int>(update_settings::defaultFrequency)).toInt();
    m_updates->setCurrentIndex(qMax(0, m_updates->findData(updates)));
    m_alternateRows->setChecked(m_settings.value(scan_settings::alternateRows, false).toBool());
}

void GeneralSection::apply()
{
    m_appearance.setLanguage(m_language->currentData().toString());
    m_appearance.save();
    m_settings.setValue(update_settings::frequency, m_updates->currentData().toInt());
    m_settings.setValue(scan_settings::alternateRows, m_alternateRows->isChecked());
    // Settings may stay open (Apply): Cancel then puts back what is saved now.
    m_themeBefore = m_appearance.theme();
    m_scaleBefore = m_appearance.scale();
    m_languageBefore = m_appearance.language();
}

void GeneralSection::showDefaults()
{
    // The computer's language when the program has it, else US English (section 8.1 items 8 and 9).
    m_language->setCurrentIndex(qMax(0, m_language->findData(Appearance::defaultLanguage(QLocale::system().name()))));
    showTheme(Theme::System);
    m_scale->setValue(100);
    m_updates->setCurrentIndex(m_updates->findData(static_cast<int>(update_settings::defaultFrequency)));
    m_alternateRows->setChecked(false);
}

void GeneralSection::askFactoryReset()
{
    // The warning first (application-requirements.md, section 12.1): Reset alone on the left, Cancel on the right.
    CMessageBox ask(CMessageBox::Warning, tr("Factory reset"),
                    tr("Every profile, template and setting will be deleted. Backup your data first if you want to "
                       "keep them. A factory reset cannot be undone."),
                    CMessageBox::Cancel, this);
    QPushButton* reset = ask.addButton(tr("Reset"), CMessageBox::ResetRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == reset) {
        emit factoryResetRequested();
    }
}

void GeneralSection::fitUpdates()
{
    m_updates->setFixedWidth(qRound(m_updates->QComboBox::sizeHint().width() * updatesWider));
}

void GeneralSection::showUpdateAnswer()
{
    if (m_updater == nullptr) {
        return;
    }
    using State = Updater::State;
    const State state = m_updater->state();
    m_checkNow->setEnabled(state != State::Checking);
    // A found update is offered in its own dialog box; the other answers stand here (section 11.1 item 5).
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_updateAnswer->setText(own && m_answerAsked ? m_updater->message() : QString());
}

void GeneralSection::revert()
{
    m_appearance.setTheme(m_themeBefore);
    m_appearance.setScale(m_scaleBefore);
    m_appearance.setLanguage(m_languageBefore);
}

} // namespace chrono_ip_scanner
