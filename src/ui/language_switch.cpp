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

#include "language_switch.h"

#include <QApplication>
#include <QEvent>
#include <QTranslator>
#include <QWidget>

#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// language_switch.cpp 1.3.111

// --- Version history ----------------------------------------------------
// v1.3.111: Initial release: the language changes at once (changelist BW)

namespace chrono_ip_scanner {

namespace {

const QString settersName = QStringLiteral("chrono-translated-texts");

// The texts of one widget, set again when Qt tells the widget the language changed.
class TextSetters : public QObject
{
public:
    explicit TextSetters(QWidget* owner)
        : QObject(owner)
    {
        setObjectName(settersName);
        owner->installEventFilter(this);
    }

    void add(std::function<void()> setTexts) { m_setters.push_back(std::move(setTexts)); }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == parent() && event->type() == QEvent::LanguageChange) {
            for (const std::function<void()>& setTexts : m_setters) {
                setTexts();
            }
        }
        return false;
    }

private:
    std::vector<std::function<void()>> m_setters;
};

} // namespace

void showLanguage(const QString& code)
{
    static QTranslator program;
    static QTranslator qtTexts;
    static QString shown = QStringLiteral("en_US");
    if (code == shown) {
        return;
    }
    shown = code;
    QApplication::removeTranslator(&qtTexts);
    QApplication::removeTranslator(&program);
    // US English needs nothing above the file setUpApplication installed. A language whose file is missing shows
    // US English too.
    if (code != QLatin1String("en_US")
        && program.load(QStringLiteral(":/i18n/chrono-ip-scanner_%1").arg(code))) {
        QApplication::installTranslator(&program);
        if (qtTexts.load(QStringLiteral(":/i18n/qtbase_%1").arg(code))) {
            QApplication::installTranslator(&qtTexts);
        }
    }
}

void showTranslated(QWidget* owner, std::function<void()> setTexts)
{
    setTexts();
    auto* setters = dynamic_cast<TextSetters*>(owner->findChild<QObject*>(settersName, Qt::FindDirectChildrenOnly));
    if (setters == nullptr) {
        setters = new TextSetters(owner);
    }
    setters->add(std::move(setTexts));
}

} // namespace chrono_ip_scanner
