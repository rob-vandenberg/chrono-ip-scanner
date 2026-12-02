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

#include "fixed_dialog.h"
#include "settings/appearance.h"
#include "version.h"
#include "settings/settings_section_registry.h"

#include "settings/program_scale.h"

#include "settings/scaled_sizes.h"

#include <QAbstractButton>
#include <QDialogButtonBox>
#include <QEvent>
#include <QKeyEvent>
#include <QMessageBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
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
// settings_window.cpp 1.1.64

// --- Version history ----------------------------------------------------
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
constexpr QSize firstSize(800, 580);
constexpr double largestPartOfScreen = 0.9;

} // namespace

SettingsWindow::SettingsWindow(const SettingsContext& context, QWidget* parent)
    : QDialog(parent)
    , m_context(context)
    , m_sidebar(new QListWidget)
    , m_pages(new QStackedWidget)
    , m_message(new QLabel)
{
    setWindowTitle(tr("Chrono IP Scanner %1 - Settings").arg(programVersion()));
    for (const SettingsSectionEntry& entry : SettingsSectionRegistry::instance().entries()) {
        SettingsSection* section = entry.create(context);
        section->load();
        section->rememberFields();
        auto* area = new QScrollArea;
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        area->setWidget(section);
        m_pages->addWidget(area);
        m_sidebar->addItem(QCoreApplication::translate("SettingsSections", entry.caption));
        m_ids.append(entry.id);
        m_sections.append(section);
    }
    m_sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_message->setTextFormat(Qt::PlainText);
    m_message->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto* restore = new QPushButton(tr("Restore Defaults"));

    // The spacing standard (APPLICATION-REQUIREMENTS.md, section 2.5, and its picture): 12 pixels at 100% on all
    // four sides, 18 between the sidebar and the section, 24 above the buttons, 6 between two buttons; all scaled.
    // The buttons stand under the section: Restore Defaults where its content starts, OK and Cancel where it ends.
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(restore);
    bottom->addWidget(m_message, 1);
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
    connect(m_sidebar, &QListWidget::currentRowChanged, this, [this](int row) {
        m_pages->setCurrentIndex(row);
        m_message->clear();
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsWindow::reject);
    connect(restore, &QPushButton::clicked, this, &SettingsWindow::restoreDefaults);
    // After every widget has its new font, in whatever order they get it.
    connect(&context.appearance, &Appearance::scaleChanged, this, &SettingsWindow::fitToScale);

    m_sidebar->setCurrentRow(0);
    fitSidebar();
    m_sizeAtFullScale = context.settings.value(sizeKey, QSizeF(firstSize)).toSizeF();
    // A size the settings file lost or damaged gives the first size.
    if (m_sizeAtFullScale.isEmpty()) {
        m_sizeAtFullScale = QSizeF(firstSize);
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
    m_sections.at(m_sidebar->currentRow())->showDefaults();
    m_message->setText(tr("%1: the defaults are shown. OK keeps them.").arg(m_sidebar->currentItem()->text()));
}

void SettingsWindow::accept()
{
    for (SettingsSection* section : std::as_const(m_sections)) {
        if (!section->finishEditing()) {
            return;
        }
    }
    for (SettingsSection* section : std::as_const(m_sections)) {
        section->apply();
    }
    QDialog::accept();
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
    m_context.settings.setValue(sizeKey, m_sizeAtFullScale);
    m_context.settings.setValue(positionKey, pos());
    QDialog::done(result);
}

void SettingsWindow::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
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
    // Esc closes it, and asks first when something was changed.
    if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
        event->accept();
        const bool changed = std::any_of(m_sections.cbegin(), m_sections.cend(),
                                         [](const SettingsSection* section) { return section->hasChanges(); });
        if (changed
            && QMessageBox::question(this, windowTitle(), tr("Discard your changes?"),
                                     QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel)
                   != QMessageBox::Discard) {
            return;
        }
        reject();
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

// As wide as its longest name.
void SettingsWindow::fitSidebar()
{
    m_sidebar->setFixedWidth(m_sidebar->sizeHintForColumn(0) + 2 * m_sidebar->frameWidth()
                             + 3 * m_sidebar->fontMetrics().horizontalAdvance(QLatin1Char('m')));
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
        resizeToScale();
        m_fitting = false;
    }, Qt::QueuedConnection);
}

void SettingsWindow::resizeToScale()
{
    // From the person's own size, so that going up and down again ends where it began.
    m_givenSize = withinScreen((m_sizeAtFullScale * m_context.appearance.scale() / 100.0).toSize());
    layout()->activate();
    resize(m_givenSize);
}

void SettingsWindow::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);
    if (isVisible() && !m_fitting && event->size() != m_givenSize) {
        m_sizeAtFullScale = QSizeF(event->size()) * 100.0 / m_context.appearance.scale();
        m_givenSize = {};
    }
}

} // namespace chrono_ip_scanner
