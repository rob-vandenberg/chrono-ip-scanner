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

#include "app_setup.h"
#include "c_message_box.h"
#include "settings/program_scale.h"
#include "toolbar_icon.h"
#include "window_spacing.h"

#include "version.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QFontDatabase>
#include <QIcon>
#include <QSettings>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// app_setup.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: CMessageBox gets the program's scaling and icons (changelist CZ)
// v1.5.131: Noto Sans 10pt, never the desktop's size (changelist CO)
// v1.3.110: The bundled Japanese font, used only on a computer without one (changelist BV)
// v1.3.109: The US English file installed for the program and the tests: the plural forms of the counts
// v1.2.87: --dark and --light: the theme of this run
// v1.1.66: Message boxes keep the spacing standard
// v0.0.21: --reset: a start as if freshly installed
// v0.0.2: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

namespace {

// Japanese needs a font with its characters. A computer without one gets the Noto Sans JP that comes with the program,
// for this program only: nothing is installed into the system. Returns the family to fall back on, or nothing.
QString japaneseFontWhenMissing()
{
    if (!QFontDatabase::families(QFontDatabase::Japanese).isEmpty()) {
        return {};
    }
    const QDir fonts(QDir(QApplication::applicationDirPath()).filePath(QStringLiteral("fonts")));
    QString family;
    for (const QString& file : {QStringLiteral("NotoSansJP-Regular.otf"), QStringLiteral("NotoSansJP-Bold.otf")}) {
        const int id = QFontDatabase::addApplicationFont(fonts.filePath(file));
        if (id >= 0 && family.isEmpty() && !QFontDatabase::applicationFontFamilies(id).isEmpty()) {
            family = QFontDatabase::applicationFontFamilies(id).first();
        }
    }
    return family;
}

} // namespace

void setUpApplication()
{
    QApplication::setOrganizationName(QStringLiteral("chrono-ip-scanner"));
    QApplication::setApplicationName(QStringLiteral("chrono-ip-scanner"));
    // Qt's message boxes keep the spacing standard too (APPLICATION-REQUIREMENTS.md, section 2.5).
    spaceMessageBoxes();
    // The program's own message boxes, drawn at its UI scaling with its own icons (decisions/D-025.md).
    CMessageBox::setScaling([](int pixels) { return scaledSize(pixels); });
    CMessageBox::setIcons([](CMessageBox::Icon icon) {
        switch (icon) {
        case CMessageBox::Information:
            return toolbarIcon(QStringLiteral("message-information"));
        case CMessageBox::Warning:
            return toolbarIcon(QStringLiteral("message-warning"));
        case CMessageBox::Critical:
            return toolbarIcon(QStringLiteral("message-critical"));
        case CMessageBox::Question:
            return toolbarIcon(QStringLiteral("message-question"));
        case CMessageBox::NoIcon:
            break;
        }
        return QIcon();
    });
    QApplication::setApplicationVersion(programVersion());
    // Wayland finds the icon and the name through the start menu entry.
    QGuiApplication::setDesktopFileName(QStringLiteral("chrono-ip-scanner"));
    QApplication::setWindowIcon(programIcon());
    QApplication::setStyle(QStringLiteral("Fusion"));
    // The program's text is Noto Sans 10pt, never the desktop's font or size (application-requirements.md, sections
    // 10.1 item 4 and 14).
    for (const char* file : {":/fonts/NotoSans-Regular.ttf", ":/fonts/NotoSans-Bold.ttf",
                             ":/fonts/NotoSansMono-Regular.ttf"}) {
        QFontDatabase::addApplicationFont(QLatin1String(file));
    }
    QFont font = QApplication::font();
    font.setFamily(QStringLiteral("Noto Sans"));
    constexpr double programPoints = 10.0;
    font.setPointSizeF(programPoints);
    if (const QString japanese = japaneseFontWhenMissing(); !japanese.isEmpty()) {
        font.setFamilies({QStringLiteral("Noto Sans"), japanese});
    }
    QApplication::setFont(font);
    // US English is the primary language (Part A section 6): the code holds its words, and its file holds the
    // singular and plural of every count ("1 step", "3 steps"). Another language is installed after it and goes first.
    static QTranslator usEnglish;
    if (usEnglish.isEmpty() && usEnglish.load(QStringLiteral(":/i18n/chrono-ip-scanner_en_US"))) {
        QApplication::installTranslator(&usEnglish);
    }
}

QIcon programIcon()
{
    return QIcon(QStringLiteral(":/art/chrono-ip-scanner.svg"));
}

QtArguments::QtArguments(int argc, char** argv)
{
    for (int index = 0; index < argc; ++index) {
        m_kept.emplace_back(argv[index]);
        if (index == 0) {
            m_kept.emplace_back(noGrabSwitch);
        }
    }
    if (m_kept.empty()) {
        m_kept.emplace_back("chrono-ip-scanner");
        m_kept.emplace_back(noGrabSwitch);
    }
    for (QByteArray& argument : m_kept) {
        m_pointers.push_back(argument.data());
    }
    m_pointers.push_back(nullptr);
    m_count = static_cast<int>(m_kept.size());
}

QStringList withoutNoGrab(QStringList arguments)
{
    if (arguments.size() > 1 && arguments.at(1) == QLatin1String(noGrabSwitch)) {
        arguments.removeAt(1);
    }
    return arguments;
}

bool resetWhenAsked(QSettings& settings, const QStringList& arguments)
{
    if (!arguments.mid(1).contains(QLatin1String(resetOption))) {
        return false;
    }
    settings.clear();
    settings.sync();
    return true;
}

std::optional<Theme> themeAsked(const QStringList& arguments)
{
    std::optional<Theme> asked;
    for (const QString& each : arguments.mid(1)) {
        if (each == QLatin1String(darkOption)) {
            asked = Theme::Dark;
        } else if (each == QLatin1String(lightOption)) {
            asked = Theme::Light;
        }
    }
    return asked;
}

} // namespace chrono_ip_scanner
