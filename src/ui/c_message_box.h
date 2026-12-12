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

#pragma once

#include <QDialog>
#include <QDialogButtonBox>
#include <QIcon>
#include <QString>

#include <functional>

class QAbstractButton;
class QLabel;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_message_box.h 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: Initial release: the message box of every Chrono program, in place of QMessageBox (changelist CZ)

// A message box of our own (decisions/D-025.md). QMessageBox wraps its text at a fixed 500 pixels whatever the font
// size, so it never scales with the program's UI scaling; this one does, up and down, with a fixed size. It is called
// as QMessageBox is: the same static calls, buttons, roles and icons, so a program changes by its name. These two
// files depend on Qt alone and are copied unchanged into every Chrono program; each program tells it, once at start,
// how large its sizes are and which icons it draws (setScaling and setIcons).
class CMessageBox : public QDialog
{
    Q_OBJECT

public:
    enum Icon { NoIcon, Information, Warning, Critical, Question };

    // The values of Qt's own standard buttons and roles, so that they read the same as QMessageBox's.
    enum StandardButton {
        NoButton = QDialogButtonBox::NoButton,
        Ok = QDialogButtonBox::Ok,
        Save = QDialogButtonBox::Save,
        SaveAll = QDialogButtonBox::SaveAll,
        Open = QDialogButtonBox::Open,
        Yes = QDialogButtonBox::Yes,
        YesToAll = QDialogButtonBox::YesToAll,
        No = QDialogButtonBox::No,
        NoToAll = QDialogButtonBox::NoToAll,
        Abort = QDialogButtonBox::Abort,
        Retry = QDialogButtonBox::Retry,
        Ignore = QDialogButtonBox::Ignore,
        Close = QDialogButtonBox::Close,
        Cancel = QDialogButtonBox::Cancel,
        Discard = QDialogButtonBox::Discard,
        Help = QDialogButtonBox::Help,
        Apply = QDialogButtonBox::Apply,
        Reset = QDialogButtonBox::Reset,
        RestoreDefaults = QDialogButtonBox::RestoreDefaults,
    };
    Q_DECLARE_FLAGS(StandardButtons, StandardButton)

    enum ButtonRole {
        InvalidRole = QDialogButtonBox::InvalidRole,
        AcceptRole = QDialogButtonBox::AcceptRole,
        RejectRole = QDialogButtonBox::RejectRole,
        DestructiveRole = QDialogButtonBox::DestructiveRole,
        ActionRole = QDialogButtonBox::ActionRole,
        HelpRole = QDialogButtonBox::HelpRole,
        YesRole = QDialogButtonBox::YesRole,
        NoRole = QDialogButtonBox::NoRole,
        ResetRole = QDialogButtonBox::ResetRole,
        ApplyRole = QDialogButtonBox::ApplyRole,
    };

    // Each program, once at start: a size at 100% as large as it is at the program's UI scaling now, and the program's
    // own icon for each kind of box. Without them the box is drawn at 100% with the style's icons.
    static void setScaling(std::function<int(int)> scaled);
    static void setIcons(std::function<QIcon(Icon)> icons);
    // The width the text wraps at by default, in pixels at 100%: QMessageBox's.
    static constexpr int defaultTextWidth = 500;

    explicit CMessageBox(QWidget* parent = nullptr);
    CMessageBox(Icon icon, const QString& title, const QString& text, StandardButtons buttons = NoButton,
                QWidget* parent = nullptr);

    void setIcon(Icon icon);
    Icon icon() const { return m_icon; }
    void setText(const QString& text);
    QString text() const;
    void setInformativeText(const QString& text);
    QString informativeText() const;
    // The width the text wraps at, in pixels at 100%; scaled with the program.
    void setTextWidth(int pixelsAtFullSize);

    void setStandardButtons(StandardButtons buttons);
    QPushButton* addButton(StandardButton button);
    QPushButton* addButton(const QString& text, ButtonRole role);
    QPushButton* button(StandardButton which) const;
    StandardButton standardButton(QAbstractButton* button) const;
    QList<QAbstractButton*> buttons() const;
    QPushButton* defaultButton() const { return m_default; }
    void setDefaultButton(QPushButton* button);
    void setDefaultButton(StandardButton button);
    void setEscapeButton(QAbstractButton* button);
    void setEscapeButton(StandardButton button);
    // The button the box was closed with; none while it is open, or when it was closed without one.
    QAbstractButton* clickedButton() const { return m_clicked; }

    // The standard button clicked, or -1 for a button of one's own (see clickedButton), as QMessageBox::exec.
    int exec() override;

    static StandardButton information(QWidget* parent, const QString& title, const QString& text,
                                      StandardButtons buttons = Ok, StandardButton defaultButton = NoButton);
    static StandardButton question(QWidget* parent, const QString& title, const QString& text,
                                   StandardButtons buttons = StandardButtons(Yes | No),
                                   StandardButton defaultButton = NoButton);
    static StandardButton warning(QWidget* parent, const QString& title, const QString& text,
                                  StandardButtons buttons = Ok, StandardButton defaultButton = NoButton);
    static StandardButton critical(QWidget* parent, const QString& title, const QString& text,
                                   StandardButtons buttons = Ok, StandardButton defaultButton = NoButton);

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    static StandardButton ask(Icon icon, QWidget* parent, const QString& title, const QString& text,
                               StandardButtons buttons, StandardButton defaultButton);
    static int scaled(int pixelsAtFullSize);
    // The button Esc and the title bar's close button press: the one set, else the only one that cancels.
    QAbstractButton* escapeButton() const;
    // Every size from the program's scaling now; the box as large as its contents, and no larger or smaller.
    void fit();

    Icon m_icon = NoIcon;
    int m_textWidth = defaultTextWidth;
    QLabel* m_iconLabel;
    QLabel* m_text;
    QLabel* m_informative;
    QDialogButtonBox* m_buttons;
    QAbstractButton* m_escape = nullptr;
    QAbstractButton* m_clicked = nullptr;
    QPushButton* m_default = nullptr;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(CMessageBox::StandardButtons)
