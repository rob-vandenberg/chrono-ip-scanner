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

#include "settings/section_shortcuts.h"
#include "c_message_box.h"
#include "settings/scaled_sizes.h"
#include "language_switch.h"

#include "settings/program_scale.h"
#include "settings/settings_section_registry.h"
#include "window_spacing.h"

#include <algorithm>

#include <QCoreApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_shortcuts.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: Each heading a group in a frame (the owner, Q295); the key box a fixed dialog box (changelist DF)
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.5.136: 24 pixels between a key and its × (changelist CT)
// v1.3.111: The list follows a change of language (changelist BW)
// v1.3.110: The words take the spare room; the keys stand beside their buttons (changelist BV, BU)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.108: Initial release: Settings > Keyboard shortcuts, as Chrono Viewer's page (changelist BS, D-018)

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<ShortcutsSection> shortcutsRegistrar(
    settings_sections::shortcuts, QT_TRANSLATE_NOOP("SettingsSections", "Keyboard shortcuts"), 500);

// The small square x and + buttons, at 100%.
constexpr int buttonPixels = 22;

bool onlyAModifier(int key)
{
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_Hyper_L:
    case Qt::Key_Hyper_R:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
    case Qt::Key_unknown:
        return true;
    default:
        return false;
    }
}

QToolButton* squareButton(const QString& text, const QString& name)
{
    auto* button = new QToolButton;
    button->setText(text);
    button->setObjectName(name);
    button->setFocusPolicy(Qt::NoFocus);
    button->setFixedSize(scaledSize(buttonPixels), scaledSize(buttonPixels));
    return button;
}

} // namespace

CatchKeyDialog::CatchKeyDialog(const QString& actionWords, QWidget* parent)
    : FixedDialog(parent)
{
    setWindowTitle(tr("Press the new key"));
    auto* layout = new QVBoxLayout(this);
    //: %1 is the name of an action
    auto* says = new QLabel(tr("Press a key for \"%1\"").arg(actionWords));
    says->setTextFormat(Qt::PlainText);
    says->setWordWrap(true);
    layout->addWidget(says);
    auto* cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(QStringLiteral("cancel-catching-a-key"));
    cancel->setFocusPolicy(Qt::NoFocus);
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    layout->addLayout(buttons);
    // 12 pixels around, 24 above the button (application-requirements.md, section 2.6).
    applySpacingStandard(layout);
}

void CatchKeyDialog::keyPressEvent(QKeyEvent* event)
{
    event->accept();
    if (onlyAModifier(event->key())) {
        return; // nothing pressed yet
    }
    if (event->key() == Qt::Key_Escape) {
        reject();
        return;
    }
    m_key = pressedKey(event->modifiers(), event->key());
    accept();
}

ShortcutsSection::ShortcutsSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_scroll(new QScrollArea)
{
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rows()->addWidget(m_scroll, 1);
    fillHeight();
    // The list built again in the language in use after a change (Part A section 5.1): the words, the headings and
    // the key names; the keys and the place in the list stay.
    showTranslated(this, [this] { showRows(); });
}

void ShortcutsSection::load()
{
    m_keys = storedKeys(m_settings);
    m_loaded = m_keys;
    showRows();
}

void ShortcutsSection::apply()
{
    storeKeys(m_settings, m_keys);
    m_loaded = m_keys;
}

void ShortcutsSection::showDefaults()
{
    m_keys = defaultKeys();
    showRows();
    emit changed();
}

bool ShortcutsSection::hasChanges() const
{
    for (qsizetype at = 0; at < m_keys.size(); ++at) {
        if (m_keys.at(at).keys != keysOf(m_loaded, m_keys.at(at).id)) {
            return true;
        }
    }
    return false;
}

QString ShortcutsSection::wordsOf(const QString& id) const
{
    const ShortcutAction* action = shortcutAction(id);
    return action != nullptr ? QCoreApplication::translate("chrono_ip_scanner::MainWindow", action->words) : id;
}

QString ShortcutsSection::placeOf(const QString& id) const
{
    // With its heading: some words stand under two headings ("Save as...", "IP").
    const ShortcutAction* action = shortcutAction(id);
    if (action == nullptr) {
        return id;
    }
    QStringList parts = {QCoreApplication::translate("KeyboardShortcuts", action->heading)};
    if (*action->subheading != '\0') {
        parts.append(QCoreApplication::translate("KeyboardShortcuts", action->subheading));
    }
    parts.append(wordsOf(id));
    return parts.join(QStringLiteral(" > "));
}

void ShortcutsSection::setKeys(const QString& id, const QList<QKeySequence>& keys)
{
    for (ActionKeys& one : m_keys) {
        if (one.id == id) {
            one.keys = keys;
        }
    }
}

void ShortcutsSection::addKey(const QString& id)
{
    CatchKeyDialog catching(wordsOf(id), this);
    catching.setObjectName(QStringLiteral("catch-a-key"));
    if (catching.exec() != QDialog::Accepted || catching.key().isEmpty()) {
        return;
    }
    const QKeySequence key = catching.key();
    QList<QKeySequence> keys = keysOf(m_keys, id);
    if (keys.contains(key) || !mayTake(id, key)) {
        return;
    }
    keys.append(key);
    setKeys(id, keys);
    showRows();
    emit changed();
}

void ShortcutsSection::removeKey(const QString& id, const QKeySequence& key)
{
    QList<QKeySequence> keys = keysOf(m_keys, id);
    keys.removeAll(key);
    setKeys(id, keys);
    showRows();
    emit changed();
}

bool ShortcutsSection::mayTake(const QString& id, const QKeySequence& key)
{
    const QString taken = actionWithKey(m_keys, key, id);
    if (taken.isEmpty()) {
        return true;
    }
    CMessageBox asking(CMessageBox::Question, tr("Keyboard shortcuts"), tr("This key has already been assigned"),
                       CMessageBox::Ok | CMessageBox::Cancel, this);
    asking.setObjectName(QStringLiteral("key-already-assigned"));
    //: %1 is the key; %2 and %3 are actions, each with its headings
    asking.setInformativeText(tr("%1 is assigned to \"%2\". Reassign it to \"%3\"?")
                                  .arg(key.toString(QKeySequence::NativeText), placeOf(taken), placeOf(id)));
    asking.setDefaultButton(CMessageBox::Cancel);
    if (asking.exec() != CMessageBox::Ok) {
        return false;
    }
    QList<QKeySequence> others = keysOf(m_keys, taken);
    others.removeAll(key);
    setKeys(taken, others);
    return true;
}

void ShortcutsSection::showRows()
{
    // Built again whole: the place in the list is kept.
    const int scrolled = m_scroll->verticalScrollBar()->value();
    auto* page = new QWidget;
    auto* column = new QVBoxLayout(page);
    column->setContentsMargins(0, 0, scaledSize(4), 0);
    // Each heading of the menus is a group: the heading in the normal font with a frame under it, its actions inside
    // (application-requirements.md, section 4; the owner, Q295). The words take all the spare room, so each key
    // stands right beside its × and + (as in Chrono Viewer). Column 2 is the room between a key and its ×: 24 pixels
    // at 100% with the spacing on both sides (the owner, changelist CT).
    constexpr int beforeRemove = 24;
    QList<QGridLayout*> grids;
    QList<QLabel*> keyLabels;
    const auto newGrid = [&grids, page](QVBoxLayout* frame) {
        auto* grid = new QGridLayout;
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setHorizontalSpacing(scaledSize(6));
        grid->setVerticalSpacing(scaledSize(2));
        grid->setColumnStretch(0, 1);
        // An empty widget holds column 2 open in every frame: Qt counts an empty column (a spacer too) as absent and
        // leaves out one of its spacings.
        auto* room = new QWidget;
        grid->addWidget(room, 0, 2);
        whenScaled(page, [grid, room] {
            room->setFixedSize(qMax(0, scaledSize(beforeRemove) - 2 * grid->horizontalSpacing()), 0);
        });
        frame->addLayout(grid);
        grids.append(grid);
        return grid;
    };
    const int indent = scaledSize(16);
    QFont bold = font();
    bold.setBold(true);
    const QColor grey = palette().color(QPalette::PlaceholderText);

    QGridLayout* grid = nullptr;
    int row = 0;
    QString heading;
    QString subheading;
    for (const ShortcutAction& action : shortcutActions()) {
        if (grid == nullptr || heading != QLatin1String(action.heading)) {
            heading = QLatin1String(action.heading);
            subheading.clear();
            auto* label = new QLabel(QCoreApplication::translate("KeyboardShortcuts", action.heading));
            grid = newGrid(addGroup(column, label, grids.isEmpty()));
            row = 0;
        }
        if (subheading != QLatin1String(action.subheading)) {
            subheading = QLatin1String(action.subheading);
            if (!subheading.isEmpty()) {
                auto* label = new QLabel(QCoreApplication::translate("KeyboardShortcuts", action.subheading));
                label->setFont(bold);
                grid->addWidget(label, row++, 0, 1, 5);
            }
        }
        auto* words = new QLabel(QCoreApplication::translate("chrono_ip_scanner::MainWindow", action.words));
        words->setObjectName(QStringLiteral("words-") + action.id);
        words->setContentsMargins(subheading.isEmpty() ? 0 : indent, 0, 0, 0);
        grid->addWidget(words, row, 0);
        const QList<QKeySequence> keys = keysOf(m_keys, action.id);
        if (keys.isEmpty()) {
            auto* none = new QLabel(tr("no key"));
            none->setObjectName(QStringLiteral("no-key-") + action.id);
            QPalette greyed = none->palette();
            greyed.setColor(QPalette::WindowText, grey);
            none->setPalette(greyed);
            grid->addWidget(none, row, 1);
            keyLabels.append(none);
        }
        for (qsizetype at = 0; at < keys.size(); ++at) {
            const QKeySequence key = keys.at(at);
            auto* shown = new QLabel(key.toString(QKeySequence::NativeText));
            shown->setObjectName(QStringLiteral("key-%1-%2").arg(action.id).arg(at));
            grid->addWidget(shown, row + static_cast<int>(at), 1);
            keyLabels.append(shown);
            QToolButton* remove =
                squareButton(QStringLiteral("×"), QStringLiteral("remove-%1-%2").arg(action.id).arg(at));
            connect(remove, &QToolButton::clicked, this, [this, id = action.id, key] { removeKey(id, key); });
            grid->addWidget(remove, row + static_cast<int>(at), 3);
        }
        QToolButton* add = squareButton(QStringLiteral("+"), QStringLiteral("add-") + action.id);
        connect(add, &QToolButton::clicked, this, [this, id = action.id] { addKey(id); });
        grid->addWidget(add, row, 4);
        row += std::max<int>(1, static_cast<int>(keys.size()));
    }
    // The keys of every frame in one column, as wide as the widest key; measured again once a new scale's font is in
    // use.
    const auto alignKeys = [grids, keyLabels] {
        int widest = 0;
        for (const QLabel* label : keyLabels) {
            widest = std::max(widest, label->sizeHint().width());
        }
        for (QGridLayout* each : grids) {
            each->setColumnMinimumWidth(1, widest);
        }
    };
    alignKeys();
    whenScaled(page, [page, alignKeys] { QMetaObject::invokeMethod(page, alignKeys, Qt::QueuedConnection); });
    column->addStretch(1);
    delete m_scroll->takeWidget();
    m_scroll->setWidget(page);
    m_scroll->verticalScrollBar()->setValue(scrolled);
}

} // namespace chrono_ip_scanner
