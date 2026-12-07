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
#include "language_switch.h"
#include "release_check.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "updater.h"
#include "version.h"

#include <algorithm>

#include <QEvent>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpacerItem>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// about_box.cpp 1.4.125

// --- Version history ----------------------------------------------------
// v1.4.125: 13 pixels between the icon and the licence text, as in Chrono Vault (changelist CK)
// v1.4.124: The name, the copyright and the link together exactly as high as the icon (changelist CJ)
// v1.3.111: Its texts follow a change of language while it is open (changelist BW)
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
// Between the icon and the licence text, in pixels at 100%, as in Chrono Vault.
constexpr int belowIcon = 13;

// The three lines beside the icon, together exactly as high as the icon, as in Chrono Vault (Part A section 10):
// the name at its top, the link at its bottom, the copyright in the middle between the middles of those two.
// When the lines need more room than the icon, they keep their own height.
class IconHighLines : public QWidget
{
public:
    IconHighLines(QLabel* icon, QLabel* name, QLabel* copyright, QLabel* link)
        : m_icon(icon)
        , m_name(name)
        , m_copyright(copyright)
        , m_link(link)
    {
        for (QLabel* label : {name, copyright, link}) {
            label->setParent(this);
        }
    }

    QSize sizeHint() const override
    {
        const QSize name = m_name->sizeHint();
        const QSize copyright = m_copyright->sizeHint();
        const QSize link = m_link->sizeHint();
        const int width = std::max({name.width(), copyright.width(), link.width()});
        const int height = std::max(m_icon->sizeHint().height(), name.height() + copyright.height() + link.height());
        return {width, height};
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    bool event(QEvent* event) override
    {
        // A line that changed its size (a new scale, font or language) asks its parent to be laid out again.
        if (event->type() == QEvent::LayoutRequest) {
            updateGeometry();
            placeLines();
        }
        return QWidget::event(event);
    }

    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        placeLines();
    }

private:
    void placeLines()
    {
        const int nameHeight = m_name->sizeHint().height();
        const int copyrightHeight = m_copyright->sizeHint().height();
        const int linkHeight = m_link->sizeHint().height();
        const int linkTop = height() - linkHeight;
        const double middle = (nameHeight / 2.0 + linkTop + linkHeight / 2.0) / 2.0;
        m_name->setGeometry(0, 0, width(), nameHeight);
        m_copyright->setGeometry(0, qRound(middle - copyrightHeight / 2.0), width(), copyrightHeight);
        m_link->setGeometry(0, linkTop, width(), linkHeight);
    }

    QLabel* m_icon;
    QLabel* m_name;
    QLabel* m_copyright;
    QLabel* m_link;
};

} // namespace

AboutBox::AboutBox(QSettings& settings, Updater& updater, QWidget* parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_updater(updater)
    , m_licence(new QPlainTextEdit)
    , m_check(new QPushButton)
    , m_answer(new QLabel)
{
    // A window with its own frame buttons, as every resizable window.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
    auto* icon = new QLabel;
    icon->setObjectName(QStringLiteral("aboutIcon"));
    auto* name = new QLabel(QStringLiteral("Chrono IP Scanner %1").arg(programVersion()));
    QFont large = name->font();
    large.setBold(true);
    large.setPointSizeF(large.pointSizeF() * 1.3);
    name->setFont(large);
    auto* copyright = new QLabel;
    auto* link = new QLabel(QStringLiteral("<a href=\"%1\">%1</a>").arg(repositoryPage.toString()));
    link->setTextFormat(Qt::RichText);
    link->setOpenExternalLinks(true);
    name->setObjectName(QStringLiteral("aboutName"));
    copyright->setObjectName(QStringLiteral("aboutCopyright"));
    link->setObjectName(QStringLiteral("aboutLink"));
    auto* lines = new IconHighLines(icon, name, copyright, link);
    whenScaled(icon, [icon, lines] {
        icon->setPixmap(programIcon().pixmap(scaledSize(iconSize), scaledSize(iconSize)));
        lines->updateGeometry();
    });
    auto* top = new QHBoxLayout;
    top->addWidget(icon, 0, Qt::AlignTop);
    top->addWidget(lines, 1, Qt::AlignTop);

    m_licence->setReadOnly(true);
    auto* close = new QPushButton;
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    // It always checks, even when Settings > General says Never (Part A 11.2).
    connect(m_check, &QPushButton::clicked, &m_updater, &Updater::checkNow);
    connect(&m_updater, &Updater::stateChanged, this, &AboutBox::showAnswer);
    m_answer->setTextFormat(Qt::PlainText);
    m_answer->setWordWrap(true);
    // In the language in use, also after a change while it is open (Part A section 5.1).
    showTranslated(this, [this, copyright, close] {
        setWindowTitle(tr("About Chrono IP Scanner"));
        copyright->setText(tr("Copyright © 2026 Rob Vandenberg"));
        m_licence->setPlainText(licenceText());
        m_check->setText(tr("Check for update"));
        close->setText(tr("Close"));
        showAnswer();
    });
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(m_check);
    buttons->addWidget(m_answer, 1);
    buttons->addWidget(close);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    // Room that makes belowIcon together with the layout's own spacing, which Qt puts on one side of a spacer only.
    auto* room = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
    layout->addSpacerItem(room);
    layout->addWidget(m_licence, 1);
    layout->addLayout(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
    whenScaled(layout, [layout, room] {
        room->changeSize(0, std::max(0, scaledSize(belowIcon) - std::max(layout->spacing(), 0)), QSizePolicy::Minimum,
                         QSizePolicy::Fixed);
        layout->invalidate();
    });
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
