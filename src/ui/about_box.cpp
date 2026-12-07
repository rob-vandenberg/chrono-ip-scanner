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
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTextDocument>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// about_box.cpp 1.4.126

// --- Version history ----------------------------------------------------
// v1.4.126: The lines 16 pixels after the icon, their last visible row 16 pixels above the licence text (the owner)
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
// Empty pixels at 100% between the icon and the lines beside it, and between the lines' last visible row and the
// licence text (the owner, 7 December 2026).
constexpr int besideIcon = 16;
constexpr int belowLines = 16;
// Empty pixels at 100% between the icon and the licence text (the owner's screenshot, 7 December 2026).
constexpr int belowIcon = 17;

// The last row of a label's text that shows anything, from the label's top: where the eye sees its text end (the
// link's underline). Drawn as the label draws it: its text in its font, from its top, without margins.
int lastVisibleRow(const QLabel* label)
{
    QTextDocument document;
    document.setDocumentMargin(0);
    document.setDefaultFont(label->font());
    if (label->textFormat() == Qt::PlainText) {
        document.setPlainText(label->text());
    } else {
        document.setHtml(label->text());
    }
    const QSize size = document.size().toSize().expandedTo(label->sizeHint());
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        document.drawContents(&painter);
    }
    for (int row = image.height() - 1; row >= 0; --row) {
        const auto* pixels = reinterpret_cast<const QRgb*>(image.constScanLine(row));
        for (int column = 0; column < image.width(); ++column) {
            if (qAlpha(pixels[column]) != 0) {
                return row;
            }
        }
    }
    return label->sizeHint().height() - 1;
}

// The icon with the name, the copyright and the link beside it, and the room below them down to the licence text.
// The lines stand 16 pixels after the icon; together at least as high as the icon, the name at their top, the link at
// their bottom, the copyright in the middle between the middles of those two (Part A section 10). Their last visible
// row is 16 pixels above the licence text, which starts 17 pixels below the icon.
class AboutHeader : public QWidget
{
public:
    AboutHeader(QLabel* icon, QLabel* name, QLabel* copyright, QLabel* link)
        : m_icon(icon)
        , m_name(name)
        , m_copyright(copyright)
        , m_link(link)
    {
        for (QLabel* label : {icon, name, copyright, link}) {
            label->setParent(this);
        }
    }

    QSize sizeHint() const override
    {
        const Places places = measure();
        const int width = places.textLeft
                          + std::max({m_name->sizeHint().width(), m_copyright->sizeHint().width(),
                                      m_link->sizeHint().width()});
        return {width, places.height};
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    bool event(QEvent* event) override
    {
        // A part that changed its size (a new scale, font or language) asks its parent to be laid out again.
        if (event->type() == QEvent::LayoutRequest) {
            updateGeometry();
            placeParts();
        }
        return QWidget::event(event);
    }

    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        placeParts();
    }

private:
    struct Places
    {
        int iconTop = 0;
        int linesTop = 0;
        int linesHeight = 0;
        int textLeft = 0;
        int height = 0;
    };

    Places measure() const
    {
        Places places;
        const QSize icon = m_icon->sizeHint();
        const int lineHeights = m_name->sizeHint().height() + m_copyright->sizeHint().height()
                                + m_link->sizeHint().height();
        places.linesHeight = std::max(icon.height(), lineHeights);
        places.textLeft = icon.width() + scaledSize(besideIcon);
        // The link's last visible row comes belowIcon - belowLines rows after the icon's last row.
        const int lastRowAfterIcon = scaledSize(belowIcon) - scaledSize(belowLines);
        const int linkTop = places.linesHeight - m_link->sizeHint().height();
        const int linesTopFromIcon = icon.height() - 1 + lastRowAfterIcon - linkLastVisibleRow() - linkTop;
        places.iconTop = std::max(0, -linesTopFromIcon);
        places.linesTop = places.iconTop + linesTopFromIcon;
        places.height = std::max(places.iconTop + icon.height() + scaledSize(belowIcon),
                                 places.linesTop + places.linesHeight);
        return places;
    }

    // Measured once per text and font of the link.
    int linkLastVisibleRow() const
    {
        if (m_measuredText != m_link->text() || m_measuredFont != m_link->font()) {
            m_measuredText = m_link->text();
            m_measuredFont = m_link->font();
            m_lastVisibleRow = lastVisibleRow(m_link);
        }
        return m_lastVisibleRow;
    }

    void placeParts()
    {
        const Places places = measure();
        const QSize icon = m_icon->sizeHint();
        const int textWidth = std::max(0, width() - places.textLeft);
        const int nameHeight = m_name->sizeHint().height();
        const int copyrightHeight = m_copyright->sizeHint().height();
        const int linkHeight = m_link->sizeHint().height();
        const int linkTop = places.linesTop + places.linesHeight - linkHeight;
        const double middle = (places.linesTop + nameHeight / 2.0 + linkTop + linkHeight / 2.0) / 2.0;
        m_icon->setGeometry(0, places.iconTop, icon.width(), icon.height());
        m_name->setGeometry(places.textLeft, places.linesTop, textWidth, nameHeight);
        m_copyright->setGeometry(places.textLeft, qRound(middle - copyrightHeight / 2.0), textWidth, copyrightHeight);
        m_link->setGeometry(places.textLeft, linkTop, textWidth, linkHeight);
    }

    QLabel* m_icon;
    QLabel* m_name;
    QLabel* m_copyright;
    QLabel* m_link;
    mutable QString m_measuredText;
    mutable QFont m_measuredFont;
    mutable int m_lastVisibleRow = 0;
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
    auto* header = new AboutHeader(icon, name, copyright, link);
    whenScaled(icon, [icon, header] {
        icon->setPixmap(programIcon().pixmap(scaledSize(iconSize), scaledSize(iconSize)));
        header->updateGeometry();
    });
    // The header holds the room down to the licence text itself, so nothing lies between them.
    auto* upper = new QVBoxLayout;
    upper->setSpacing(0);
    upper->addWidget(header);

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
    upper->addWidget(m_licence, 1);
    layout->addLayout(upper, 1);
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
