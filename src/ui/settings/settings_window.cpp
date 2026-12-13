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


#include "settings/settings_window.h"
#include "c_message_box.h"

#include "language_switch.h"
#include "window_place.h"
#include "settings/info_pane.h"

#include "fixed_dialog.h"
#include "settings/appearance.h"
#include "settings/settings_section_registry.h"

#include "settings/program_scale.h"

#include "settings/scaled_sizes.h"

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QCloseEvent>
#include <QDialogButtonBox>
#include <QEvent>
#include <QKeyEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QStyle>
#include <QResizeEvent>
#include <QScreen>
#include <QGridLayout>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_window.cpp 1.5.154

// --- Version history ----------------------------------------------------
// v1.5.154: Page Up and Page Down open the previous and next section, wherever the focus is, except in a
//           number box or a dropdown (changelist DL)
// v1.5.151: The height always measured from General, never a fixed 596 (changelist DI)
// v1.5.150: The least height is General measured at the scale in use, as in Chrono Thumbnails (changelist DH)
// v1.5.149: The close button runs Cancel after the close request, so Discard and Save delete the window (changelist DG)
// v1.5.148: The title "%1 - Settings": the program name outside the translated text (changelist DF)
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.5.140: Sizes kept without the Details pane while it widens the window (changelist CX)
// v1.5.139: 760 x 596: the sidebar and the Factory reset frame end on the same row (changelist CW)
// v1.5.137: The smallest and the first size are 760 x 632 of content, without the title bar (changelist CU)
// v1.5.131: A window; its title without the version; the sidebar at least 160 px; the Restore defaults question and
//           the Unsaved changes warning on Cancel, Esc and the close button (application-requirements.md, changelist CO)
// v1.3.111: Its title, the section names and Restore Defaults follow a change of language (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.96: Apply is greyed while no change is pending
// v1.2.87: Apply, where the desktop puts it: what OK does, without closing
// v1.1.70: Restore Defaults asks first; no message after it
// v1.1.66: First 960 by 640, smallest 720 by 640, the title bar included
// v1.1.64: 18 pixels between the sidebar and the section, 24 above the buttons, Restore Defaults at the left
// v1.0.58: A margin of 12 pixels on all four sides; the button row has none of its own
// v1.0.53: Room above the buttons; their right edge on the sections' right edge, as much room below
// v1.0.51: Enter never presses OK; Esc asks first when something was changed
// v1.0.47: Profiles and Services are one section: no link between them any more
// v1.0.43: A double-click on a service in Profiles shows it in Services
// v1.0.35: An edit not saved yet is asked about on OK, Cancel and closing
// v0.0.22: Centred on the main window the first time
// v0.0.3: Initial release, adapted from Chrono Rename; it also keeps its place

namespace chrono_ip_scanner {

namespace {

constexpr QLatin1StringView sizeKey("settings-window/size-at-full-scale");
constexpr QLatin1StringView positionKey("settings-window/position");
// Window sizes are content, without the title bar and frame, at 100% (the owner, changelist CU). The width is this; the
// height is never a number: it is General measured at the scale in use (generalFit), so the bottom of the sidebar and
// of the Factory reset frame are on the same row (the owner, changelists CW, DH and DI).
constexpr int windowWidth = 760;
constexpr double largestPartOfScreen = 0.9;

} // namespace

SettingsWindow::SettingsWindow(const SettingsContext& context, QWidget* parent)
    : QDialog(parent)
    , m_context(context)
    , m_sidebar(new QListWidget)
    , m_pages(new QStackedWidget)
{
    // A window, never a dialog box (application-requirements.md, section 2.2): minimize, maximize and close.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    for (const SettingsSectionEntry& entry : SettingsSectionRegistry::instance().entries()) {
        SettingsSection* section = entry.create(context);
        section->load();
        section->rememberFields();
        section->watchFields();
        connect(section, &SettingsSection::changed, this, &SettingsWindow::showApply);
        auto* area = new QScrollArea;
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        area->setWidget(section);
        m_pages->addWidget(area);
        m_sidebar->addItem(QString());
        if (entry.id == settings_sections::general) {
            m_general = section;
            section->installEventFilter(this);
        }
        m_ids.append(entry.id);
        m_sections.append(section);
    }
    m_sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // OK, Apply and Cancel in the order of the desktop's own dialogs.
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel);
    auto* restore = new QPushButton;

    // The spacing standard (APPLICATION-REQUIREMENTS.md, section 2.5, and its picture): 12 pixels at 100% on all
    // four sides, 18 between the sidebar and the section, 24 above the buttons, 6 between two buttons; all scaled.
    // The buttons stand under the section: Restore Defaults where its content starts, OK, Apply and Cancel where it
    // ends.
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(restore);
    bottom->addStretch(1);
    bottom->addWidget(buttons);
    auto* layout = new QGridLayout(this);
    setScaledMargins(layout, QMargins(12, 12, 12, 12));
    whenScaled(layout, [layout, bottom] {
        layout->setHorizontalSpacing(scaledSize(18));
        layout->setVerticalSpacing(scaledSize(24));
        bottom->setSpacing(scaledSize(6));
    });
    layout->addWidget(m_sidebar, 0, 0);
    layout->addWidget(m_pages, 0, 1);
    layout->addLayout(bottom, 1, 1);
    layout->setRowStretch(0, 1);
    layout->setColumnStretch(1, 1);

    // Enter never presses a button of the window by itself (keyPressEvent): none, in the sections either, is drawn as
    // the one Enter presses.
    for (QPushButton* each : findChildren<QPushButton*>()) {
        each->setAutoDefault(false);
        each->setDefault(false);
    }
    connect(m_sidebar, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsWindow::cancel);
    m_apply = buttons->button(QDialogButtonBox::Apply);
    connect(m_apply, &QPushButton::clicked, this, &SettingsWindow::apply);
    // Nothing to apply yet (the owner, 4 December 2026).
    showApply();
    connect(restore, &QPushButton::clicked, this, &SettingsWindow::restoreDefaults);
    // After every widget has its new font, in whatever order they get it.
    connect(&context.appearance, &Appearance::scaleChanged, this, &SettingsWindow::fitToScale);

    m_sidebar->setCurrentRow(0);
    // Page Up and Page Down go to the previous and next section, wherever the focus is in the window (pageKey).
    qApp->installEventFilter(this);
    // In the language in use, also after it changes in Settings > General; the sidebar as wide as its longest name.
    showTranslated(this, [this, restore] {
        //: %1 is the program's name, never translated
        setWindowTitle(tr("%1 - Settings").arg(QStringLiteral("Chrono IP Scanner")));
        const QList<SettingsSectionEntry> entries = SettingsSectionRegistry::instance().entries();
        for (int row = 0; row < m_sidebar->count() && row < entries.size(); ++row) {
            m_sidebar->item(row)->setText(QCoreApplication::translate("SettingsSections", entries.at(row).caption));
        }
        restore->setText(tr("Restore Defaults"));
        fitSidebar();
    });
    m_firstTime = !context.settings.contains(sizeKey);
    m_sizeAtFullScale = context.settings.value(sizeKey).toSizeF();
    m_sizeChosen = context.settings.contains(sizeKey);
    // A size the settings file lost or damaged gives the first size: the measured one.
    if (m_sizeAtFullScale.isEmpty()) {
        m_sizeChosen = false;
    }
    resizeToScale();
    // Its place as it was left (REQUIREMENTS.md, Part A section 3), as long as that place is on a screen now.
    const QPoint kept = context.settings.value(positionKey).toPoint();
    if (context.settings.contains(positionKey) && QGuiApplication::screenAt(kept + QPoint(1, 1)) != nullptr) {
        move(kept);
    } else {
        // The first time (or a place no screen shows now): centred on the main window (Part A section 3).
        centreOnMainWindow(this);
    }
}

void SettingsWindow::showSection(const QString& id)
{
    if (const qsizetype row = m_ids.indexOf(id); row >= 0) {
        m_sidebar->setCurrentRow(static_cast<int>(row));
    }
}

QString SettingsWindow::currentSection() const
{
    return m_ids.value(m_sidebar->currentRow());
}

SettingsSection* SettingsWindow::section(const QString& id) const
{
    return m_sections.value(m_ids.indexOf(id));
}

void SettingsWindow::restoreDefaults()
{
    // Asked first, the same in every program and every section (application-requirements.md, section 5.3 rule 3);
    // Cancel is what Enter and Esc choose.
    CMessageBox ask(CMessageBox::Warning, tr("Restore defaults"), tr("Restore the default values on this page?"),
                    CMessageBox::Cancel, this);
    QPushButton* restore = ask.addButton(tr("Restore Defaults"), CMessageBox::AcceptRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == restore) {
        m_sections.at(m_sidebar->currentRow())->showDefaults();
    }
}

void SettingsWindow::cancel()
{
    const bool changed = std::any_of(m_sections.cbegin(), m_sections.cend(),
                                     [](const SettingsSection* section) { return section->hasChanges(); });
    if (!changed) {
        reject();
        return;
    }
    // The warning on Cancel, Esc and the close button (application-requirements.md, section 5.3 rule 7): Discard
    // alone on the left, Save and Cancel on the right.
    CMessageBox ask(CMessageBox::Warning, tr("Unsaved changes"), tr("Save the changes you made in Settings?"),
                    CMessageBox::Save | CMessageBox::Cancel, this);
    QPushButton* discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == discard) {
        reject();
    } else if (ask.clickedButton() == ask.button(CMessageBox::Save)) {
        accept();
    }
}

void SettingsWindow::closeEvent(QCloseEvent* event)
{
    // The title bar's close button is a click on Cancel, warning included (section 5.3 rule 6). The close request is
    // turned down and Cancel runs once it is over: run inside it, Discard or Save would only hide the window (Qt sees
    // a close under way), the close request would end turned down, and the hidden window would never be deleted, so
    // Settings > Options... could not open it again (changelist DG).
    event->ignore();
    QMetaObject::invokeMethod(this, &SettingsWindow::cancel, Qt::QueuedConnection);
}

void SettingsWindow::accept()
{
    if (apply()) {
        QDialog::accept();
    }
}

bool SettingsWindow::apply()
{
    for (SettingsSection* section : std::as_const(m_sections)) {
        if (!section->finishEditing()) {
            return false;
        }
    }
    for (SettingsSection* section : std::as_const(m_sections)) {
        section->apply();
        // What is saved now is what Esc compares with.
        section->rememberFields();
    }
    showApply();
    emit applied();
    return true;
}

void SettingsWindow::showApply()
{
    // Before the buttons exist, a section that changes while it is built has nothing to show yet.
    if (m_apply == nullptr) {
        return;
    }
    m_apply->setEnabled(std::any_of(m_sections.cbegin(), m_sections.cend(),
                                    [](const SettingsSection* section) { return section->hasChanges(); }));
}

void SettingsWindow::reject()
{
    bool keep = false;
    for (SettingsSection* section : std::as_const(m_sections)) {
        if (!section->finishEditing()) {
            return;
        }
        keep = keep || section->keepsOnCancel();
    }
    // The person chose to save an edit: what they saved is kept, with the rest, as OK does.
    if (keep) {
        for (SettingsSection* section : std::as_const(m_sections)) {
            section->apply();
        }
        QDialog::accept();
        return;
    }
    for (SettingsSection* section : std::as_const(m_sections)) {
        section->revert();
    }
    QDialog::reject();
}

void SettingsWindow::done(int result)
{
    // Kept without the Details pane, whose own width is kept beside it (the owner, Q267).
    if (InfoPane::widensWindow(this)) {
        m_sizeAtFullScale = QSizeF(size() - QSize(InfoPane::extraWidth(this), 0)) * 100.0 / m_context.appearance.scale();
    }
    // Only a size the person chose: until then the window opens as small as General allows, at every scale.
    if (m_sizeChosen) {
        m_context.settings.setValue(sizeKey, m_sizeAtFullScale);
    }
    m_context.settings.setValue(positionKey, pos());
    QDialog::done(result);
}

void SettingsWindow::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    layout()->activate();
    keepSmallest();
    if (m_firstTime) {
        m_firstTime = false;
        // Some desktops tell the title bar's size only once the window is on screen: centred on the main window again
        // then, unless it has a place of its own already.
        QMetaObject::invokeMethod(this, [this] {
            if (!m_context.settings.contains(positionKey)) {
                centreOnMainWindow(this);
            }
        }, Qt::QueuedConnection);
    }
    // The button box makes OK the default as it is shown, before this: taken back, Enter never presses OK.
    for (QPushButton* each : findChildren<QPushButton*>()) {
        each->setDefault(false);
    }
}

void SettingsWindow::keyPressEvent(QKeyEvent* event)
{
    // A lot can be changed here, over a long time: Enter never closes the window (the owner, 2 December 2026). On a
    // push button that has the focus it presses that button; OK only when OK has the focus. A tick box or a round
    // button is left alone, as Qt leaves it.
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (auto* button = qobject_cast<QPushButton*>(focusWidget()); button != nullptr && button->isEnabled()) {
            button->click();
        }
        event->accept();
        return;
    }
    // Esc is a click on Cancel (section 5.3 rule 5).
    if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
        event->accept();
        cancel();
        return;
    }
    QDialog::keyPressEvent(event);
}

void SettingsWindow::changeEvent(QEvent* event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        fitSidebar();
    }
}

void SettingsWindow::fitSidebar()
{
    // At least 160 pixels at 100%, wider when the longest name needs it, with 12 pixels after that name
    // (application-requirements.md, section 3.2 item 4).
    constexpr int narrowest = 160;
    constexpr int afterName = 12;
    m_sidebar->setFixedWidth(qMax(scaledSize(narrowest), m_sidebar->sizeHintForColumn(0) + 2 * m_sidebar->frameWidth()
                                                             + scaledSize(afterName)));
}

QSize SettingsWindow::withinScreen(const QSize& size) const
{
    return screen() == nullptr ? size : size.boundedTo(screen()->availableGeometry().size() * largestPartOfScreen);
}

void SettingsWindow::fitToScale()
{
    m_fitting = true;
    QMetaObject::invokeMethod(this, [this] {
        fitSidebar();
        layout()->activate();
        keepSmallest();
        resizeToScale();
        m_fitting = false;
    }, Qt::QueuedConnection);
}

void SettingsWindow::resizeToScale()
{
    // From the person's own size, so that going up and down again ends where it began.
    const QSize atScale = m_sizeChosen ? (m_sizeAtFullScale * m_context.appearance.scale() / 100.0).toSize()
                                       : generalFit();
    m_givenSize = withinScreen(atScale + QSize(InfoPane::extraWidth(this), 0));
    layout()->activate();
    resize(m_givenSize);
}

QSize SettingsWindow::generalFit() const
{
    // As high as General needs at the scale in use, so that the bottom line of its last frame is level with the bottom
    // of the sidebar and the page never needs a scroll bar: the window's edges, General's page, the room above the
    // buttons and the buttons, as in Chrono Thumbnails (changelists DH and DI). Never more than the screen holds, so
    // that the window can always be made to fit and its buttons stay in reach.
    const auto* grid = qobject_cast<QGridLayout*>(layout());
    const QMargins margins = grid->contentsMargins();
    const int height = margins.top() + m_general->sizeHint().height() + grid->verticalSpacing()
                     + grid->itemAtPosition(1, 1)->sizeHint().height() + margins.bottom();
    return withinScreen(QSize(scaledSize(windowWidth), height));
}

void SettingsWindow::keepSmallest()
{
    const QSize smallest = generalFit();
    // The first size is the smallest one until the person chooses another; set first, so that the resize this causes
    // is not taken for the person's own.
    if (!m_sizeChosen) {
        m_givenSize = smallest + QSize(InfoPane::extraWidth(this), 0);
    }
    setMinimumSize(smallest);
    if (!m_sizeChosen && isVisible() && size() != m_givenSize) {
        layout()->activate();
        resize(m_givenSize);
    }
}

bool SettingsWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_general && event->type() == QEvent::LayoutRequest) {
        QMetaObject::invokeMethod(this, &SettingsWindow::keepSmallest, Qt::QueuedConnection);
    }
    if (event->type() == QEvent::KeyPress && pageKey(watched, static_cast<QKeyEvent*>(event))) {
        return true;
    }
    return QDialog::eventFilter(watched, event);
}

bool SettingsWindow::pageKey(QObject* watched, const QKeyEvent* key)
{
    // Page Up and Page Down open the previous and next section of the sidebar, wherever the focus is in this window:
    // the sidebar, the slider, a list, a field. Only a number box or a dropdown, which have a use of their own for
    // these keys, keeps them; a dropdown's open list is a window of its own and keeps them too. At either end nothing
    // happens (the owner, changelist DL).
    if ((key->key() != Qt::Key_PageUp && key->key() != Qt::Key_PageDown) || key->modifiers() != Qt::NoModifier) {
        return false;
    }
    auto* widget = qobject_cast<QWidget*>(watched);
    if (widget == nullptr || widget->window() != this) {
        return false;
    }
    for (QWidget* part = widget; part != nullptr && part != this; part = part->parentWidget()) {
        if (qobject_cast<QAbstractSpinBox*>(part) != nullptr || qobject_cast<QComboBox*>(part) != nullptr) {
            return false;
        }
    }
    const int row = m_sidebar->currentRow() + (key->key() == Qt::Key_PageDown ? 1 : -1);
    if (row >= 0 && row < m_sidebar->count()) {
        m_sidebar->setCurrentRow(row);
    }
    return true;
}

void SettingsWindow::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);
    // While a Details pane widens it, its own size is the size without the pane: taken as it closes (changelist CX).
    if (isVisible() && !m_fitting && event->size() != m_givenSize && !InfoPane::widensWindow(this)) {
        m_sizeAtFullScale = QSizeF(event->size()) * 100.0 / m_context.appearance.scale();
        m_sizeChosen = true;
        m_givenSize = {};
    }
}

} // namespace chrono_ip_scanner
