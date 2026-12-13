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

#include "update_available_dialog.h"
#include "c_message_box.h"
#include "window_spacing.h"

#include "settings/program_scale.h"
#include "updater.h"
#include "language_switch.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QIcon>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>
#include <QWindow>

// --- Version ------------------------------------------------------------
// update_available_dialog.cpp 1.5.152

// --- Version history ----------------------------------------------------
// v1.5.152: Modal, except the automatic offer until one of its buttons is clicked, which stays above the
//           program's other windows meanwhile (changelist DJ)
// v1.5.148: No icon on the Close and Cancel button on Windows (changelist DF)
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.5.131: The buttons and titles of application-requirements.md 11.4: Skip This Update, Update, Close; only Stop;
//           Installing update with Cancel; Update complete with Restart and Later; Download stopped and Installation
//           cancelled in boxes of their own (changelist CO)
// v1.3.111: Its texts follow a change of language while it is open (changelist BW)
// v1.1.66: The spacing standard (12 around, 24 above the buttons)
// v0.0.30: Close after the install closes only the box (the owner, Q31)
// v0.0.29: Initial release

namespace chrono_ip_scanner {

namespace {

// Whether buttons show icons, as the program's other buttons do: on Linux, never on Windows (Qt's own hint).
bool buttonsHaveIcons(const QWidget* widget)
{
    return widget->style()->styleHint(QStyle::SH_DialogButtonBox_ButtonsHaveIcons, nullptr, widget) != 0;
}

// The width of its text, in pixels at 100%, so the box keeps its width from step to step.
constexpr int textWidth = 420;
constexpr int progressSteps = 1000;

QString link(const QString& address, const QString& text)
{
    return QStringLiteral("<a href=\"%1\">%2</a>").arg(address.toHtmlEscaped(), text.toHtmlEscaped());
}

} // namespace

UpdateAvailableDialog::UpdateAvailableDialog(Updater& updater, QWidget* parent)
    : FixedDialog(parent)
    , m_updater(updater)
    , m_message(new QLabel)
    , m_notes(new QLabel)
    , m_folder(new QLabel)
    , m_progress(new QProgressBar)
    , m_problem(new QLabel)
    , m_buttons(new QDialogButtonBox)
    , m_skip(new QPushButton)
    , m_download(new QPushButton)
    , m_stop(new QPushButton)
    , m_install(new QPushButton)
    , m_restart(new QPushButton)
    , m_close(nullptr)
{
    for (QLabel* label : {m_message, m_problem}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
    }
    for (QLabel* label : {m_notes, m_folder}) {
        label->setTextFormat(Qt::RichText);
        label->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
        connect(label, &QLabel::linkActivated, this, [](const QString& address) {
            QDesktopServices::openUrl(address.startsWith(QLatin1String("https://")) ? QUrl(address)
                                                                                     : QUrl::fromLocalFile(address));
        });
    }
    whenScaled(this, [this] {
        for (QLabel* label : {m_message, m_problem}) {
            label->setFixedWidth(scaledSize(textWidth));
        }
    });
    m_progress->setRange(0, progressSteps);

    // Skip This Update alone on the left; Update, Install or Restart, then Close, Cancel or Later on the right
    // (application-requirements.md, section 11.4).
    m_buttons->addButton(m_skip, QDialogButtonBox::ResetRole);
    m_buttons->addButton(m_download, QDialogButtonBox::AcceptRole);
    m_buttons->addButton(m_stop, QDialogButtonBox::ActionRole);
    m_buttons->addButton(m_install, QDialogButtonBox::AcceptRole);
    m_buttons->addButton(m_restart, QDialogButtonBox::AcceptRole);
    m_close = new QPushButton;
    m_buttons->addButton(m_close, QDialogButtonBox::RejectRole);
    connect(m_skip, &QPushButton::clicked, this, [this] {
        m_updater.skipThisVersion();
        hide();
    });
    // From the automatic offer, Update leads on to the download, modal like every dialog box (section 2.5 rule 4).
    connect(m_download, &QPushButton::clicked, this, [this] {
        if (windowModality() == Qt::NonModal) {
            showInFront();
        }
        m_updater.download();
    });
    connect(m_stop, &QPushButton::clicked, &m_updater, &Updater::stopDownload);
    connect(m_install, &QPushButton::clicked, &m_updater, &Updater::install);
    connect(m_restart, &QPushButton::clicked, this, [this] { m_updater.restart(); });
    // While the system installs it is Cancel, which asks the installer to stop; otherwise it closes the dialog box.
    connect(m_close, &QPushButton::clicked, this, [this] {
        if (m_updater.state() == Updater::State::Installing) {
            m_updater.cancelInstall();
        } else {
            reject();
        }
    });
    connect(&m_updater, &Updater::downloadStopped, this, [this] {
        hide();
        confirm(tr("Download stopped"),
                tr("The download has been stopped.\nThe partially downloaded file has been removed."));
    });
    connect(&m_updater, &Updater::installationCancelled, this, [this] {
        hide();
        confirm(tr("Installation cancelled"), tr("The installation has been cancelled.\nThe update has not been installed."));
    });

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_message);
    layout->addWidget(m_notes);
    layout->addWidget(m_folder);
    layout->addWidget(m_progress);
    layout->addWidget(m_problem);
    layout->addWidget(m_buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);

    connect(&m_updater, &Updater::stateChanged, this, &UpdateAvailableDialog::showState);
    connect(&m_updater, &Updater::progressChanged, this,
            [this] { m_progress->setValue(static_cast<int>(m_updater.progress() * progressSteps)); });
    // In the language in use, also after a change while it is open (Part A section 5.1).
    showTranslated(this, [this] {
        m_skip->setText(tr("Skip This Update"));
        m_download->setText(tr("Update"));
        m_stop->setText(tr("Stop"));
        m_install->setText(tr("Install"));
        m_restart->setText(tr("Restart"));
        showState();
    });
}

void UpdateAvailableDialog::showQuietly()
{
    if (isVisible()) {
        return;
    }
    setWindowModality(Qt::NonModal);
    belongToMainWindow();
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    show();
    setAttribute(Qt::WA_ShowWithoutActivating, false);
    // Until one of its buttons is clicked, it stands above each window of the program that opens (section 2.5 rule 4).
    qApp->installEventFilter(this);
}

void UpdateAvailableDialog::showInFront()
{
    qApp->removeEventFilter(this);
    // Qt makes a window modal only as it is shown, so the offer that was shown without blocking is shown again.
    if (isVisible() && windowModality() != Qt::WindowModal) {
        hide();
    }
    setWindowModality(Qt::WindowModal);
    belongToMainWindow();
    show();
    raise();
    activateWindow();
}

void UpdateAvailableDialog::belongToMainWindow()
{
    if (windowHandle() != nullptr && parentWidget() != nullptr && parentWidget()->window()->windowHandle() != nullptr) {
        windowHandle()->setTransientParent(parentWidget()->window()->windowHandle());
    }
}

bool UpdateAvailableDialog::eventFilter(QObject* watched, QEvent* event)
{
    // Another window of the program that opens while the automatic offer waits (Settings, a window of its own) gets
    // the offer above it, so a click on it never hides the offer; a box that blocks the whole program keeps its own
    // place in front. It is placed above the program's windows only, never above other programs.
    if (watched == this && event->type() == QEvent::Hide) {
        qApp->removeEventFilter(this);
        return FixedDialog::eventFilter(watched, event);
    }
    auto* window = qobject_cast<QWidget*>(watched);
    const bool shown = event->type() == QEvent::Show;
    if (window != nullptr && window != this && window->isWindow() && (shown || event->type() == QEvent::Hide)
        && (window->windowType() == Qt::Window || window->windowType() == Qt::Dialog)
        && window->windowModality() != Qt::ApplicationModal && isVisible() && windowModality() == Qt::NonModal
        && windowHandle() != nullptr && window->windowHandle() != nullptr) {
        if (shown) {
            windowHandle()->setTransientParent(window->windowHandle());
            raise();
        } else if (windowHandle()->transientParent() == window->windowHandle()) {
            // That window closes: the offer belongs to the main window again, so it does not go with it.
            belongToMainWindow();
            raise();
        }
    }
    return FixedDialog::eventFilter(watched, event);
}

void UpdateAvailableDialog::showState()
{
    using State = Updater::State;
    const State state = m_updater.state();
    if (state != State::Available && state != State::Downloading && state != State::Downloaded
        && state != State::Installing && state != State::Installed) {
        hide();
        return;
    }
    const QString version = m_updater.newVersion();
    setWindowTitle(state == State::Installed    ? tr("Update complete")
                   : state == State::Installing ? tr("Installing update")
                   : state == State::Downloaded ? tr("Update downloaded")
                                                : tr("Update available"));
    m_message->setText(m_updater.message());
    const QString page = m_updater.releasePage();
    m_notes->setText(page.isEmpty() ? QString() : link(page, tr("What is new in version %1 (on GitHub)").arg(version)));
    m_notes->setVisible(!page.isEmpty() && (state == State::Available || state == State::Downloading));
    const QString folder = m_updater.downloadFolder();
    m_folder->setText(link(folder, tr("Saved in %1").arg(folder)));
    // Not while the system installs (section 11.4 step 3).
    m_folder->setVisible(!folder.isEmpty() && state == State::Downloaded);
    m_progress->setVisible(state == State::Downloading);
    m_problem->setText(m_updater.problem());
    m_problem->setVisible(!m_updater.problem().isEmpty());

    m_skip->setVisible(state == State::Available);
    m_download->setVisible(state == State::Available);
    m_stop->setVisible(state == State::Downloading);
    m_install->setVisible(state == State::Downloaded);
    m_restart->setVisible(state == State::Installed);
    // Close with the offer and the downloaded file, Cancel while the system installs, Later after it; only Stop
    // while the file downloads (section 11.4).
    m_close->setVisible(state != State::Downloading);
    // Its icon on Linux only: on Windows buttons have no icons (application-requirements.md, section 9.4 item 6).
    const bool withIcon = buttonsHaveIcons(this);
    if (state == State::Installing) {
        m_close->setText(tr("Cancel"));
        m_close->setIcon(withIcon ? style()->standardIcon(QStyle::SP_DialogCancelButton) : QIcon());
    } else if (state == State::Installed) {
        m_close->setText(tr("Later"));
        m_close->setIcon({});
    } else {
        m_close->setText(tr("Close"));
        m_close->setIcon(withIcon ? style()->standardIcon(QStyle::SP_DialogCloseButton) : QIcon());
    }
    QPushButton* first = state == State::Available    ? m_download
                         : state == State::Downloaded ? m_install
                         : state == State::Installed  ? m_restart
                                                      : nullptr;
    for (QPushButton* button : {m_download, m_install, m_restart}) {
        button->setDefault(button == first);
        button->setAutoDefault(button == first);
    }
    if (first != nullptr && isActiveWindow()) {
        first->setFocus();
    }
    refit();
}

void UpdateAvailableDialog::confirm(const QString& title, const QString& text)
{
    // Only Close (section 11.4 steps 2 and 3).
    CMessageBox box(CMessageBox::Information, title, text, CMessageBox::Close, parentWidget());
    box.exec();
}

void UpdateAvailableDialog::refit()
{
    if (!isVisible()) {
        return; // FixedDialog fits and centres it when it shows
    }
    layout()->activate();
    setFixedSize(sizeHint());
}

void UpdateAvailableDialog::reject()
{
    switch (m_updater.state()) {
    case Updater::State::Downloading:
    case Updater::State::Installing:
        return; // Esc and the close button do nothing while the file downloads or the system installs
    case Updater::State::Installed:
        break; // the new version runs after a restart; until then this one goes on
    default:
        m_updater.putAside();
        break;
    }
    QDialog::reject();
}

} // namespace chrono_ip_scanner
