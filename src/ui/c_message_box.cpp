// SPDX-License-Identifier: AGPL-3.0-only
//
// CMessageBox, the message box of every Chrono program.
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

#include "c_message_box.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QStyle>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// c_message_box.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: Initial release: the message box of every Chrono program, in place of QMessageBox (changelist CZ)

namespace {

// Sizes at 100%, scaled with the program (application-requirements.md, the spacing standard).
constexpr int edge = 12;          // between the box's edge and its contents, on all four sides
constexpr int besideIcon = 12;    // between the icon and the text
constexpr int betweenTexts = 6;   // between the text and the informative text
constexpr int aboveButtons = 24;  // above the row of buttons
constexpr int iconSize = 32;      // the icon, as QMessageBox draws it at 100%

std::function<int(int)>& scaling()
{
    static std::function<int(int)> function;
    return function;
}

std::function<QIcon(CMessageBox::Icon)>& icons()
{
    static std::function<QIcon(CMessageBox::Icon)> function;
    return function;
}

} // namespace

void CMessageBox::setScaling(std::function<int(int)> scaled)
{
    scaling() = std::move(scaled);
}

void CMessageBox::setIcons(std::function<QIcon(Icon)> given)
{
    icons() = std::move(given);
}

int CMessageBox::scaled(int pixelsAtFullSize)
{
    return scaling() ? scaling()(pixelsAtFullSize) : pixelsAtFullSize;
}

CMessageBox::CMessageBox(QWidget* parent)
    : QDialog(parent)
    , m_iconLabel(new QLabel)
    , m_text(new QLabel)
    , m_informative(new QLabel)
    , m_buttons(new QDialogButtonBox(Qt::Horizontal))
{
    // A dialog box: a fixed size and only a close button in its title bar.
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    setModal(true);
    const auto selectable = Qt::TextInteractionFlags(style()->styleHint(QStyle::SH_MessageBox_TextInteractionFlags, nullptr, this));
    for (QLabel* label : {m_text, m_informative}) {
        label->setTextFormat(Qt::AutoText);
        label->setTextInteractionFlags(selectable);
        label->setOpenExternalLinks(true);
    }
    m_text->setObjectName(QStringLiteral("c_msgbox_label"));
    m_informative->setObjectName(QStringLiteral("c_msgbox_informative_label"));
    m_informative->hide();
    m_iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    m_iconLabel->hide();
    auto* grid = new QGridLayout(this);
    grid->setSizeConstraint(QLayout::SetFixedSize);
    grid->addWidget(m_iconLabel, 0, 0, 2, 1, Qt::AlignTop);
    grid->addWidget(m_text, 0, 1);
    grid->addWidget(m_informative, 1, 1);
    grid->addWidget(m_buttons, 2, 0, 1, 2);
    connect(m_buttons, &QDialogButtonBox::clicked, this, [this](QAbstractButton* clicked) {
        m_clicked = clicked;
        const StandardButton which = standardButton(clicked);
        done(which == NoButton ? -1 : int(which));
    });
}

CMessageBox::CMessageBox(Icon icon, const QString& title, const QString& text, StandardButtons buttons,
                         QWidget* parent)
    : CMessageBox(parent)
{
    setWindowTitle(title);
    setIcon(icon);
    setText(text);
    setStandardButtons(buttons);
}

void CMessageBox::setIcon(Icon icon)
{
    m_icon = icon;
    m_iconLabel->setVisible(icon != NoIcon);
}

void CMessageBox::setText(const QString& text)
{
    m_text->setText(text);
}

QString CMessageBox::text() const
{
    return m_text->text();
}

void CMessageBox::setInformativeText(const QString& text)
{
    m_informative->setText(text);
    m_informative->setVisible(!text.isEmpty());
}

QString CMessageBox::informativeText() const
{
    return m_informative->text();
}

void CMessageBox::setTextWidth(int pixelsAtFullSize)
{
    m_textWidth = std::max(1, pixelsAtFullSize);
}

void CMessageBox::setStandardButtons(StandardButtons buttons)
{
    m_buttons->setStandardButtons(QDialogButtonBox::StandardButtons(int(buttons)));
}

QPushButton* CMessageBox::addButton(StandardButton button)
{
    return m_buttons->addButton(QDialogButtonBox::StandardButton(button));
}

QPushButton* CMessageBox::addButton(const QString& text, ButtonRole role)
{
    return m_buttons->addButton(text, QDialogButtonBox::ButtonRole(role));
}

QPushButton* CMessageBox::button(StandardButton which) const
{
    return m_buttons->button(QDialogButtonBox::StandardButton(which));
}

CMessageBox::StandardButton CMessageBox::standardButton(QAbstractButton* button) const
{
    return StandardButton(int(m_buttons->standardButton(button)));
}

QList<QAbstractButton*> CMessageBox::buttons() const
{
    return m_buttons->buttons();
}

void CMessageBox::setDefaultButton(QPushButton* button)
{
    if (m_default != nullptr) {
        m_default->setDefault(false);
    }
    m_default = button;
    if (button != nullptr) {
        button->setDefault(true);
        button->setFocus();
    }
}

void CMessageBox::setDefaultButton(StandardButton which)
{
    setDefaultButton(button(which));
}

void CMessageBox::setEscapeButton(QAbstractButton* button)
{
    m_escape = button;
}

void CMessageBox::setEscapeButton(StandardButton which)
{
    setEscapeButton(button(which));
}

QAbstractButton* CMessageBox::escapeButton() const
{
    // As QMessageBox: the one set; else the button that cancels, else the one that says no, else the only one.
    if (m_escape != nullptr) {
        return m_escape;
    }
    const QList<QAbstractButton*> all = m_buttons->buttons();
    for (const QDialogButtonBox::ButtonRole role : {QDialogButtonBox::RejectRole, QDialogButtonBox::NoRole}) {
        for (QAbstractButton* each : all) {
            if (m_buttons->buttonRole(each) == role) {
                return each;
            }
        }
    }
    return all.size() == 1 ? all.first() : nullptr;
}

int CMessageBox::exec()
{
    m_clicked = nullptr;
    if (m_default == nullptr) {
        // As QMessageBox: without a default of its own, the first button that accepts or says yes.
        for (QAbstractButton* each : m_buttons->buttons()) {
            const QDialogButtonBox::ButtonRole role = m_buttons->buttonRole(each);
            if (auto* push = qobject_cast<QPushButton*>(each);
                push != nullptr && (role == QDialogButtonBox::AcceptRole || role == QDialogButtonBox::YesRole)) {
                setDefaultButton(push);
                break;
            }
        }
    }
    return QDialog::exec();
}

void CMessageBox::fit()
{
    QLayout* grid = layout();
    const int margin = scaled(edge);
    grid->setContentsMargins(margin, margin, margin, margin);
    auto* cells = static_cast<QGridLayout*>(grid);
    cells->setHorizontalSpacing(scaled(besideIcon));
    cells->setVerticalSpacing(scaled(betweenTexts));
    // The room above the buttons is 24 pixels at 100%, the texts' own spacing included.
    m_buttons->setContentsMargins(0, std::max(0, scaled(aboveButtons) - scaled(betweenTexts)), 0, 0);
    if (m_icon != NoIcon) {
        static constexpr QStyle::StandardPixmap pictures[] = {QStyle::SP_MessageBoxInformation,
                                                               QStyle::SP_MessageBoxInformation,
                                                               QStyle::SP_MessageBoxWarning,
                                                               QStyle::SP_MessageBoxCritical,
                                                               QStyle::SP_MessageBoxQuestion};
        const QIcon picture = icons() ? icons()(m_icon) : style()->standardIcon(pictures[m_icon], nullptr, this);
        const int side = scaled(iconSize);
        m_iconLabel->setPixmap(picture.pixmap(QSize(side, side), devicePixelRatioF()));
        m_iconLabel->setFixedSize(side, side);
    }
    // The texts on one line when they fit the width, wrapped at it when they do not: the width scaled with the
    // program, so the whole box is as much smaller or larger as its words.
    const int wrapsAt = scaled(m_textWidth);
    int widest = 0;
    for (QLabel* label : {m_text, m_informative}) {
        label->setWordWrap(false);
        label->setMinimumWidth(0);
        label->setMaximumWidth(QWIDGETSIZE_MAX);
        if (!label->isHidden()) {
            widest = std::max(widest, label->sizeHint().width());
        }
    }
    const int width = std::min(widest, wrapsAt);
    for (QLabel* label : {m_text, m_informative}) {
        label->setWordWrap(widest > wrapsAt);
        label->setFixedWidth(width);
    }
    grid->invalidate();
    grid->activate();
}

void CMessageBox::showEvent(QShowEvent* event)
{
    fit();
    QDialog::showEvent(event);
    if (m_default != nullptr) {
        m_default->setFocus();
    }
}

void CMessageBox::keyPressEvent(QKeyEvent* event)
{
    // Esc presses the button that cancels; with none, it does nothing, as in QMessageBox.
    if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
        if (QAbstractButton* escape = escapeButton()) {
            escape->click();
        }
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

void CMessageBox::closeEvent(QCloseEvent* event)
{
    // The title bar's close button is Esc.
    if (m_clicked == nullptr) {
        if (QAbstractButton* escape = escapeButton()) {
            escape->click();
        } else {
            event->ignore();
            return;
        }
    }
    QDialog::closeEvent(event);
}

CMessageBox::StandardButton CMessageBox::ask(Icon icon, QWidget* parent, const QString& title, const QString& text,
                                             StandardButtons buttons, StandardButton defaultButton)
{
    CMessageBox box(icon, title, text, buttons, parent);
    if (defaultButton != NoButton) {
        box.setDefaultButton(defaultButton);
    }
    box.exec();
    return box.clickedButton() != nullptr ? box.standardButton(box.clickedButton()) : NoButton;
}

CMessageBox::StandardButton CMessageBox::information(QWidget* parent, const QString& title, const QString& text,
                                                     StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Information, parent, title, text, buttons, defaultButton);
}

CMessageBox::StandardButton CMessageBox::question(QWidget* parent, const QString& title, const QString& text,
                                                  StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Question, parent, title, text, buttons, defaultButton);
}

CMessageBox::StandardButton CMessageBox::warning(QWidget* parent, const QString& title, const QString& text,
                                                 StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Warning, parent, title, text, buttons, defaultButton);
}

CMessageBox::StandardButton CMessageBox::critical(QWidget* parent, const QString& title, const QString& text,
                                                  StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Critical, parent, title, text, buttons, defaultButton);
}
