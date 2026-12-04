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
#include "main_window.h"
#include "settings/appearance.h"
#include "single_instance.h"

#include <QApplication>
#include <QSettings>
#include <QStringList>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// main.cpp 1.3.110

// --- Version history ----------------------------------------------------
// v1.3.110: Qt's own texts in the chosen language too (changelist BV)
// v1.3.109: US English comes from setUpApplication; another language is installed after it
// v1.2.87: --dark and --light: the theme of this run
// v0.0.21: --reset: a start as if freshly installed
// v0.0.3: The theme, the scaling and the language before the first window
// v0.0.2: Initial release: -nograb, one running program, the settings, the translation

int main(int argc, char* argv[])
{
    // The program's own arguments, before Qt is given its own copy (L-9).
    QStringList ownArguments;
    for (int index = 0; index < argc; ++index) {
        ownArguments.append(QString::fromLocal8Bit(argv[index]));
    }
    // Before Qt takes it for the first window.
    const QByteArray activationToken = qgetenv("XDG_ACTIVATION_TOKEN");
    // No dropdown, menu or pop-up ever takes the whole system's keyboard and mouse (L-9).
    chrono_ip_scanner::QtArguments qtArguments(argc, argv);
    QApplication application(qtArguments.count(), qtArguments.values());
    chrono_ip_scanner::setUpApplication();
    // Runs once: a second start brings the first to the front and ends (REQUIREMENTS.md, Part A section 1).
    chrono_ip_scanner::SingleInstance single;
    if (!single.becomeTheOnlyOne(activationToken)) {
        return 0;
    }
    QSettings settings;
    // --reset: as if freshly installed; only the running program may do it, so after the check above.
    chrono_ip_scanner::resetWhenAsked(settings, ownArguments);
    // The theme, the scaling and the language of Settings > General, before the first window; --dark or --light
    // chooses the theme of this run.
    chrono_ip_scanner::Appearance appearance(settings, chrono_ip_scanner::themeAsked(ownArguments));
    // US English is installed by setUpApplication; another language goes first when its translation exists.
    // Qt's own texts (buttons, the file and print windows, key names) in that language too; English needs none.
    QTranslator translator;
    QTranslator qtTexts;
    if (appearance.language() != QLatin1String("en_US")
        && translator.load(QStringLiteral(":/i18n/chrono-ip-scanner_%1").arg(appearance.language()))) {
        QApplication::installTranslator(&translator);
        if (qtTexts.load(QStringLiteral(":/i18n/qtbase_%1").arg(appearance.language()))) {
            QApplication::installTranslator(&qtTexts);
        }
    }
    chrono_ip_scanner::MainWindow window(settings, appearance);
    QObject::connect(&single, &chrono_ip_scanner::SingleInstance::showRequested, &window,
                     &chrono_ip_scanner::MainWindow::comeToFront);
    window.show();
    return QApplication::exec();
}
