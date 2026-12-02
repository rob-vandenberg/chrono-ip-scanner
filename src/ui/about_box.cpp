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

#include "about_box.h"
#include "window_spacing.h"

#include "app_setup.h"
#include "fixed_dialog.h"
#include "release_check.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "updater.h"
#include "version.h"

#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// about_box.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: The spacing standard; the licence text flows in paragraphs
// v0.0.29: Check for update uses the update of Part A section 11; its answers shown in the box
// v0.0.22: Centred on the main window the first time
// v0.0.12: Initial release

namespace chrono_ip_scanner {

namespace {

const QString geometryKey = QStringLiteral("about/geometry");
// Its first size, in pixels at 100% (the example of the chrono programs).
constexpr int firstWidth = 560;
constexpr int firstHeight = 440;
constexpr int iconSize = 64;

} // namespace

AboutBox::AboutBox(QSettings& settings, Updater& updater, QWidget* parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_updater(updater)
    , m_licence(new QPlainTextEdit)
    , m_check(new QPushButton(tr("Check for update")))
    , m_answer(new QLabel)
{
    setWindowTitle(tr("About Chrono IP Scanner"));
    // A window with its own frame buttons, as every resizable window.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
    auto* icon = new QLabel;
    whenScaled(icon, [icon] { icon->setPixmap(programIcon().pixmap(scaledSize(iconSize), scaledSize(iconSize))); });
    auto* name = new QLabel(QStringLiteral("Chrono IP Scanner %1").arg(programVersion()));
    QFont large = name->font();
    large.setBold(true);
    large.setPointSizeF(large.pointSizeF() * 1.3);
    name->setFont(large);
    auto* copyright = new QLabel(tr("Copyright © 2026 Rob Vandenberg"));
    auto* link = new QLabel(QStringLiteral("<a href=\"%1\">%1</a>").arg(repositoryPage.toString()));
    link->setTextFormat(Qt::RichText);
    link->setOpenExternalLinks(true);
    auto* words = new QVBoxLayout;
    words->addWidget(name);
    words->addWidget(copyright);
    words->addWidget(link);
    auto* top = new QHBoxLayout;
    top->addWidget(icon, 0, Qt::AlignTop);
    top->addLayout(words, 1);

    m_licence->setReadOnly(true);
    m_licence->setPlainText(licenceText());
    auto* close = new QPushButton(tr("Close"));
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    // It always checks, even when Settings > General says Never (Part A 11.2).
    connect(m_check, &QPushButton::clicked, &m_updater, &Updater::checkNow);
    connect(&m_updater, &Updater::stateChanged, this, &AboutBox::showAnswer);
    m_answer->setTextFormat(Qt::PlainText);
    m_answer->setWordWrap(true);
    showAnswer();
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(m_check);
    buttons->addWidget(m_answer, 1);
    buttons->addWidget(close);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(m_licence, 1);
    layout->addLayout(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
    setScaledWindowSize(this, QSize(firstWidth, firstHeight));
    // Its size and place as it was left; the first time centred on the main window (Part A section 3).
    if (!restoreGeometry(m_settings.value(geometryKey).toByteArray())) {
        centreOnMainWindow(this);
    }
}

QString AboutBox::licenceText() const
{
    QFile file(QStringLiteral(":/LICENSE"));
    const QString text = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    // The file breaks every line; each paragraph flows here, so it wraps with the window (the owner, 2 December 2026).
    QStringList paragraphs;
    QStringList lines;
    for (const QString& line : text.split(QLatin1Char('\n'))) {
        if (line.trimmed().isEmpty()) {
            if (!lines.isEmpty()) {
                paragraphs.append(lines.join(QLatin1Char(' ')));
                lines.clear();
            }
            continue;
        }
        lines.append(line.trimmed());
    }
    if (!lines.isEmpty()) {
        paragraphs.append(lines.join(QLatin1Char(' ')));
    }
    return tr("Chrono IP Scanner %1: GNU Affero General Public License, version 3").arg(programVersion())
           + QStringLiteral("\n\n") + paragraphs.join(QStringLiteral("\n\n"));
}

void AboutBox::done(int result)
{
    m_settings.setValue(geometryKey, saveGeometry());
    QDialog::done(result);
}

void AboutBox::showAnswer()
{
    using State = Updater::State;
    const State state = m_updater.state();
    m_check->setEnabled(state != State::Checking);
    // A found update is offered in its own box; the box shows the other answers itself (Part A 11.8).
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_answer->setText(own ? m_updater.message() : QString());
}

} // namespace chrono_ip_scanner
