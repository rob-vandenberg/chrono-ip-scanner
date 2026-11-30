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

#include "app_setup.h"
#include "fixed_dialog.h"
#include "release_check.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "version.h"

#include <QDesktopServices>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// about_box.cpp 0.0.22

// --- Version history ----------------------------------------------------
// v0.0.22: Centred on the main window the first time
// v0.0.12: Initial release

namespace chrono_ip_scanner {

namespace {

const QString geometryKey = QStringLiteral("about/geometry");
// Its first size, in pixels at 100% (the example of the chrono programs).
constexpr int firstWidth = 560;
constexpr int firstHeight = 440;
constexpr int iconSize = 64;
constexpr int waitMilliseconds = 10000;

} // namespace

AboutBox::AboutBox(QSettings& settings, QWidget* parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_licence(new QPlainTextEdit)
    , m_check(new QPushButton(tr("Check for update")))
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
    connect(m_check, &QPushButton::clicked, this, &AboutBox::checkForUpdate);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(m_check);
    buttons->addStretch(1);
    buttons->addWidget(close);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(m_licence, 1);
    layout->addLayout(buttons);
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
    return tr("Chrono IP Scanner %1: GNU Affero General Public License, version 3").arg(programVersion())
           + QStringLiteral("\n\n") + text;
}

void AboutBox::done(int result)
{
    m_settings.setValue(geometryKey, saveGeometry());
    QDialog::done(result);
}

void AboutBox::checkForUpdate()
{
    if (m_network == nullptr) {
        m_network = new QNetworkAccessManager(this);
    }
    m_check->setEnabled(false);
    QNetworkRequest request(latestReleaseQuestion);
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(waitMilliseconds);
    QNetworkReply* reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_check->setEnabled(true);
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const ReleaseAnswer answer = readRelease(reply->readAll(), status, programVersion());
        switch (answer.kind) {
        case ReleaseAnswer::Kind::Newer:
            if (QMessageBox::question(this, windowTitle(),
                                      tr("Chrono IP Scanner %1 is out; this is %2. Open its page?")
                                          .arg(answer.version, programVersion()))
                == QMessageBox::Yes) {
                QDesktopServices::openUrl(answer.page.isValid() ? answer.page : repositoryPage);
            }
            break;
        case ReleaseAnswer::Kind::Current:
            QMessageBox::information(this, windowTitle(), tr("This is the newest version, %1.").arg(programVersion()));
            break;
        case ReleaseAnswer::Kind::NoRelease:
            QMessageBox::information(this, windowTitle(), tr("No release has been published yet."));
            break;
        case ReleaseAnswer::Kind::Unreadable:
            QMessageBox::warning(this, windowTitle(),
                                 tr("GitHub could not be reached. Is this computer connected to the internet?"));
            break;
        }
    });
}

} // namespace chrono_ip_scanner
