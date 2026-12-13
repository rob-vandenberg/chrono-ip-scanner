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

#include "settings/section_apps.h"
#include "c_message_box.h"
#include "language_switch.h"

#include "app_links.h"
#include "service_type.h"
#include "settings/app_link_window.h"
#include "settings/app_links_draft.h"
#include "settings/program_scale.h"
#include "settings/round_button.h"
#include "settings/scan_setup_draft.h"
#include "settings/settings_section_registry.h"
#include "window_place.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// section_apps.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: "Add Application" in title case (changelist DF)
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.3.116: The three dots on a circle, as above Profiles, Services; a double-click on a card edits it (changelist CA)
// v1.3.114: Initial release: the app links as cards, each with its menu, and Add application (changelist BZ)

namespace chrono_ip_scanner {

namespace {

// Last in the sidebar, after Keyboard shortcuts (the owner, changelist BX).
const SettingsSectionRegistrar<AppsSection> appsRegistrar(settings_sections::apps,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Apps"), 600);

const QString star = QStringLiteral("★");

} // namespace

AppsSection::AppsSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_draft(AppLinksDraft::shared(context.settings))
    , m_services(ScanSetupDraft::shared(context.settings))
    , m_scroll(new QScrollArea)
{
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rows()->addWidget(m_scroll, 1);
    fillHeight();
    // The cards follow the draft, also when the Edit service window chooses a default, and the services' names.
    connect(m_draft.get(), &AppLinksDraft::changed, this, [this] {
        showCards();
        emit changed();
    });
    connect(m_services.get(), &ScanSetupDraft::servicesChanged, this, &AppsSection::showCards);
    showTranslated(this, [this] { showCards(); });
    // The round three dots as large as the scale draws them.
    whenScaled(this, [this] { showCards(); });
}

void AppsSection::load()
{
    m_draft->load();
}

void AppsSection::apply()
{
    m_draft->save();
}

void AppsSection::showDefaults()
{
    AppLinks made = readyMadeLinks();
    m_draft->setLinks(made);
}

bool AppsSection::hasChanges() const
{
    return m_draft->differs();
}

QStringList AppsSection::sharedServices(const AppLink& link) const
{
    QStringList shared;
    for (const ServiceEntry& entry : m_services->services().services) {
        if (opens(link, entry.key, entry.type) && m_draft->links().linksFor(entry.key, entry.type).size() > 1) {
            shared.append(entry.key);
        }
    }
    return shared;
}

QString AppsSection::opensText(const AppLink& link) const
{
    const AppLinks& links = m_draft->links();
    const ServiceList& list = m_services->services();
    auto isDefault = [&links, &link](const QString& key, const QString& type) {
        const AppLink* chosen = links.defaultFor(key, type);
        return chosen != nullptr && chosen->key == link.key;
    };
    QStringList parts;
    for (const QString& type : link.types) {
        // A whole type: starred when the link is the default of every service of that type.
        bool all = true;
        for (const ServiceEntry& entry : list.services) {
            if (entry.type == type) {
                all = all && isDefault(entry.key, type);
            }
        }
        //: %1 is a service type; the app link opens every service of that type
        const QString text = tr("%1 (all)").arg(typeName(type));
        parts.append(all && isDefault({}, type) ? star + text : text);
    }
    for (const QString& key : link.services) {
        const ServiceEntry* entry = list.service(key);
        if (entry != nullptr) {
            parts.append(isDefault(key, entry->type) ? star + entry->name : entry->name);
        }
    }
    return parts.isEmpty() ? tr("No services") : parts.join(QStringLiteral(", "));
}

QWidget* AppsSection::card(const AppLink& link)
{
    auto* frame = new QFrame;
    frame->setObjectName(QStringLiteral("card-") + link.key);
    frame->setFrameShape(QFrame::StyledPanel);
    auto* inside = new QHBoxLayout(frame);
    auto* lines = new QVBoxLayout;
    inside->addLayout(lines, 1);
    auto* name = new QLabel(link.name);
    name->setTextFormat(Qt::PlainText);
    QFont bold = name->font();
    bold.setBold(true);
    name->setFont(bold);
    lines->addWidget(name);
    auto* services = new QLabel(opensText(link));
    services->setObjectName(QStringLiteral("opens-") + link.key);
    services->setTextFormat(Qt::PlainText);
    services->setWordWrap(true);
    lines->addWidget(services);
    auto* command = new QLabel(link.associated ? tr("The operating system's associated application")
                                               : (link.program + QLatin1Char(' ') + link.options).trimmed());
    command->setObjectName(QStringLiteral("command-") + link.key);
    command->setTextFormat(Qt::PlainText);
    command->setWordWrap(true);
    command->setForegroundRole(QPalette::PlaceholderText);
    lines->addWidget(command);

    // The three dots in the top right corner, drawn on a circle as above Profiles, Services: Edit, Make default
    // for, Delete (the owner, topic Q195 and changelist CA).
    auto* dots = new RoundButton;
    dots->setObjectName(QStringLiteral("menu-") + link.key);
    dots->setText(QString(QChar(0x22EE))); // ⋮
    dots->setPopupMode(QToolButton::InstantPopup);
    dots->setToolTip(tr("More"));
    QFont large = font();
    large.setPointSizeF(large.pointSizeF() * 1.6);
    large.setBold(true);
    dots->setFont(large);
    // 28 pixels at 100%, as the three dots above Profiles, Services.
    dots->setFixedSize(scaledSize(28), scaledSize(28));
    auto* menu = new QMenu(dots);
    menu->setObjectName(QStringLiteral("card-menu-") + link.key);
    const QString key = link.key;
    menu->addAction(tr("Edit"), this, [this, key] { editLink(key); });
    const QStringList shared = sharedServices(link);
    if (!shared.isEmpty()) {
        QMenu* defaults = menu->addMenu(tr("Make default for"));
        defaults->setObjectName(QStringLiteral("make-default-") + link.key);
        for (const QString& serviceKey : shared) {
            const ServiceEntry* entry = m_services->services().service(serviceKey);
            QAction* action = defaults->addAction(entry->name);
            action->setCheckable(true);
            const AppLink* chosen = m_draft->links().defaultFor(serviceKey, entry->type);
            action->setChecked(chosen != nullptr && chosen->key == key);
            connect(action, &QAction::triggered, this, [this, serviceKey, key] {
                AppLinks links = m_draft->links();
                links.setDefault(serviceKey, key);
                m_draft->setLinks(links);
            });
        }
    }
    menu->addAction(tr("Delete"), this, [this, key] { deleteLink(key); });
    dots->setMenu(menu);
    // The menu moves itself as it appears, its right edge on the button's right edge.
    menu->installEventFilter(this);
    inside->addWidget(dots, 0, Qt::AlignTop);
    // A double-click anywhere on the card edits it (the owner, changelist CA); the three dots keep theirs.
    frame->setProperty("linkKey", link.key);
    frame->installEventFilter(this);
    return frame;
}

void AppsSection::showCards()
{
    // Built again whole: the place in the list is kept.
    const int scrolled = m_scroll->verticalScrollBar()->value();
    auto* page = new QWidget;
    auto* list = new QVBoxLayout(page);
    list->setContentsMargins(0, 0, scaledSize(4), 0);
    for (const AppLink& link : m_draft->links().sortedLinks()) {
        list->addWidget(card(link));
    }
    auto* add = new QPushButton(tr("Add Application"));
    add->setObjectName(QStringLiteral("add-application"));
    connect(add, &QPushButton::clicked, this, &AppsSection::addLink);
    auto* addRow = new QHBoxLayout;
    addRow->addWidget(add);
    addRow->addStretch(1);
    list->addLayout(addRow);
    list->addStretch(1);
    // Later, not now: a card's own menu may be what asked for the change.
    if (QWidget* before = m_scroll->takeWidget()) {
        before->deleteLater();
    }
    m_scroll->setWidget(page);
    m_scroll->verticalScrollBar()->setValue(scrolled);
}

bool AppsSection::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Show) {
        auto* menu = qobject_cast<QMenu*>(watched);
        auto* button = menu != nullptr ? qobject_cast<QToolButton*>(menu->parentWidget()) : nullptr;
        if (button != nullptr) {
            const QPoint corner = button->mapToGlobal(QPoint(button->width(), 0));
            menu->move(corner.x() - menu->width(), menu->y());
        }
    }
    if (event->type() == QEvent::MouseButtonDblClick) {
        const QString key = watched->property("linkKey").toString();
        if (!key.isEmpty()) {
            editLink(key);
            return true;
        }
    }
    return SettingsSection::eventFilter(watched, event);
}

void AppsSection::addLink()
{
    AppLinkWindow window({}, m_services->services(), this);
    window.setObjectName(QStringLiteral("app-link-window"));
    new WindowPlace(&window, m_settings, QStringLiteral("app-link-window/place"));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    AppLinks links = m_draft->links();
    AppLink link = window.link();
    link.key = links.newKey();
    links.links.append(link);
    m_draft->setLinks(links);
}

void AppsSection::editLink(const QString& key)
{
    const AppLink* found = m_draft->links().link(key);
    if (found == nullptr) {
        return;
    }
    AppLinkWindow window(*found, m_services->services(), this);
    window.setObjectName(QStringLiteral("app-link-window"));
    new WindowPlace(&window, m_settings, QStringLiteral("app-link-window/place"));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    AppLinks links = m_draft->links();
    for (AppLink& each : links.links) {
        if (each.key == key) {
            each = window.link();
        }
    }
    m_draft->setLinks(links);
}

void AppsSection::deleteLink(const QString& key)
{
    const AppLink* found = m_draft->links().link(key);
    if (found == nullptr) {
        return;
    }
    CMessageBox asking(CMessageBox::Question, tr("Delete"),
                       //: %1 is the name of an app link
                       tr("Delete the application \"%1\"?").arg(found->name), CMessageBox::Yes | CMessageBox::No, this);
    asking.setObjectName(QStringLiteral("delete-application"));
    asking.setDefaultButton(CMessageBox::No);
    if (asking.exec() != CMessageBox::Yes) {
        return;
    }
    AppLinks links = m_draft->links();
    links.links.removeIf([&key](const AppLink& link) { return link.key == key; });
    links.defaults.removeIf([&key](const QHash<QString, QString>::iterator it) { return it.value() == key; });
    m_draft->setLinks(links);
}

} // namespace chrono_ip_scanner
