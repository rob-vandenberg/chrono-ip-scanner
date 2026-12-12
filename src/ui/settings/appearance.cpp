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


#include "settings/appearance.h"

#include "language_switch.h"
#include "settings/program_scale.h"
#include "settings/scaled_style.h"

#include <QApplication>
#include <QLocale>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>

#include <algorithm>

// --- Version ------------------------------------------------------------
// appearance.cpp 1.5.131

// --- Version history ----------------------------------------------------
// v1.5.131: The named colours of the theme file; menu_base in both themes; no desktop icon theme (changelist CO)
// v1.3.111: A language chosen is shown at once, as the theme and the scale are (changelist BW)
// v1.3.110: 13 languages, each named in its own language, never translated (changelist BV)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.87: A theme asked for on the command line wins over the stored one, without being stored
// v1.1.70: The icons follow the program's theme: Breeze in the light one, Breeze Dark in the dark one
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

namespace {

// The group "appearance", never "general": Qt writes that one as [%General] and reads it back as "General", so the
// program would never find its own values (Chrono Rename's D-011).
const QString appearanceGroup = QStringLiteral("appearance/");
constexpr QLatin1StringView themeField("theme");
constexpr QLatin1StringView scaleField("scale");
constexpr QLatin1StringView languageField("language");

QVariant keptValue(const QSettings& settings, QLatin1StringView name, const QVariant& byDefault = {})
{
    return settings.value(appearanceGroup + name, byDefault);
}
constexpr int standardScale = 100;

} // namespace

Appearance::Appearance(QSettings& settings, std::optional<Theme> asked, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_theme(asked.value_or(themeFromName(keptValue(settings, themeField).toString())))
    , m_language(languageOf(settings))
{
    if (qobject_cast<ScaledStyle*>(QApplication::style()) == nullptr) {
        QApplication::setStyle(new ScaledStyle(QStyleFactory::create(QStringLiteral("Fusion"))));
    }
    // A value that is not a number gives the standard size, never the smallest.
    bool isNumber = false;
    const int scale = keptValue(settings, scaleField, standardScale).toInt(&isNumber);
    setProgramScale(isNumber ? scale : standardScale);
    // The first start of each person chooses the language once (section 8.1 item 8): it is kept from then on.
    if (!settings.contains(appearanceGroup + languageField)) {
        settings.setValue(appearanceGroup + languageField, m_language);
    }
    showTheme();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_theme == Theme::System) {
            showTheme();
        }
    });
}

QList<Appearance::Language> Appearance::languages()
{
    // Each language named in its own language, never translated, so a person finds their own whatever the program
    // shows (as in Chrono Viewer); in the order of those names.
    return {
        {.code = QStringLiteral("da"), .name = QStringLiteral("Dansk")},
        {.code = QStringLiteral("de"), .name = QStringLiteral("Deutsch")},
        {.code = QStringLiteral("en_GB"), .name = QStringLiteral("English (United Kingdom)")},
        {.code = QStringLiteral("en_US"), .name = QStringLiteral("English (United States)")},
        {.code = QStringLiteral("es"), .name = QStringLiteral("Español")},
        {.code = QStringLiteral("fr"), .name = QStringLiteral("Français")},
        {.code = QStringLiteral("it"), .name = QStringLiteral("Italiano")},
        {.code = QStringLiteral("nl"), .name = QStringLiteral("Nederlands")},
        {.code = QStringLiteral("nb"), .name = QStringLiteral("Norsk bokmål")},
        {.code = QStringLiteral("pt_PT"), .name = QStringLiteral("Português (Portugal)")},
        {.code = QStringLiteral("fi"), .name = QStringLiteral("Suomi")},
        {.code = QStringLiteral("sv"), .name = QStringLiteral("Svenska")},
        {.code = QStringLiteral("ja"), .name = QStringLiteral("日本語")},
    };
}

QString Appearance::defaultLanguage(const QString& computer)
{
    // The computer's language when the program has it, else US English (application-requirements.md, section 8.1
    // item 8): first the language with its country (en_GB, pt_PT), then the language alone (nl_BE gives nl).
    const QList<Language> known = languages();
    const auto has = [&known](const QString& code) {
        return std::any_of(known.cbegin(), known.cend(), [&code](const Language& language) { return language.code == code; });
    };
    if (has(computer)) {
        return computer;
    }
    const QString alone = computer.section(QLatin1Char('_'), 0, 0);
    // English and Portuguese are kept by their country: another English is US English, Brazilian is not pt_PT.
    if (alone != QLatin1String("en") && alone != QLatin1String("pt") && has(alone)) {
        return alone;
    }
    // Norwegian without its written form is Bokmål.
    if (alone == QLatin1String("no")) {
        return QStringLiteral("nb");
    }
    return QStringLiteral("en_US");
}

QString Appearance::languageOf(const QSettings& settings)
{
    const QString kept = keptValue(settings, languageField, defaultLanguage(QLocale::system().name())).toString();
    // A language this version does not have shows US English.
    const QList<Language> known = languages();
    const bool isKnown = std::any_of(known.cbegin(), known.cend(), [&kept](const Language& language) {
        return language.code == kept;
    });
    return isKnown ? kept : QStringLiteral("en_US");
}

void Appearance::showTheme()
{
    const bool dark = isDark(m_theme);
    // The named colours answer from this theme from now on; the icons follow it (toolbarIcon).
    useDarkColours(dark);
    const QPalette palette = dark ? darkPalette() : lightPalette();
    QApplication::setPalette(palette);
    // Every menu and every dropdown list has menu_base, in both themes (application-requirements.md, section 9.3.6).
    QPalette menus = palette;
    for (const QPalette::ColorRole role : {QPalette::Window, QPalette::Base, QPalette::Button}) {
        menus.setColor(role, themeColour(ThemeColour::MenuBase));
    }
    for (const char* kind : {"QMenu", "QComboBoxPrivateContainer", "QComboBoxListView"}) {
        QApplication::setPalette(menus, kind);
    }
    emit themeChanged();
}

void Appearance::setTheme(Theme theme)
{
    if (theme != m_theme) {
        m_theme = theme;
        showTheme();
    }
}

int Appearance::scale() const
{
    return programScale();
}

void Appearance::setScale(int percent)
{
    if (validProgramScale(percent) != programScale()) {
        setProgramScale(percent);
        emit scaleChanged();
    }
}

void Appearance::setLanguage(const QString& language)
{
    m_language = language;
    showLanguage(language);
}

void Appearance::save()
{
    m_settings.setValue(appearanceGroup + themeField, themeName(m_theme));
    m_settings.setValue(appearanceGroup + scaleField, scale());
    m_settings.setValue(appearanceGroup + languageField, m_language);
}

} // namespace chrono_ip_scanner
