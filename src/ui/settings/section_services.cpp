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

#include "settings/section_services.h"

#include "settings/scan_setup_draft.h"
#include "settings/service_editor.h"
#include "settings/settings_section_registry.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSet>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_services.cpp 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: selectService, for a double-click in Settings > Profiles
// v1.0.41: Two columns: the tree on the left, the service on the right with the profiles it is ticked in
// v1.0.39: The chosen row is scrolled into view; the message line shows only with a message
// v1.0.38: Counts in proper English: "1 profile", "3 profiles"
// v1.0.37: Deleting says in how many profiles; Export and Import carry the profiles
// v1.0.35: The services list: a tree of groups and services, an edit part, groups edited in the tree, Export and
//          Import (replaces the ticks of 1.0.32, which go to the profiles)
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<ServicesSection> registrar(settings_sections::services,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Services"), 310);

constexpr int keyRole = Qt::UserRole;
constexpr int groupRole = Qt::UserRole + 1;
const QString proposedName = QStringLiteral("chrono-ip-scanner-services.json");

// "SMTP (25)", "DNS (53 TCP+UDP)", "Home Assistant (8123; 8200-8210 UDP)".
QString caption(const ServiceEntry& service)
{
    QStringList lines;
    for (const PortLine& line : service.lines) {
        lines.append(line.protocol == ServiceProtocol::Tcp ? line.ports.trimmed()
                                                           : line.ports.trimmed() + QLatin1Char(' ') + protocolText(line.protocol));
    }
    return QStringLiteral("%1 (%2)").arg(service.name, lines.join(QStringLiteral("; ")));
}

} // namespace

ServicesSection::ServicesSection(const SettingsContext& context)
    : m_draft(ScanSetupDraft::shared(context.settings))
    , m_tree(new QTreeWidget)
    , m_editor(new ServiceEditor)
    , m_addGroup(new QPushButton(tr("Add group")))
    , m_deleteGroup(new QPushButton(tr("Delete group")))
    , m_new(new QPushButton(tr("New")))
    , m_save(new QPushButton(tr("Save")))
    , m_delete(new QPushButton(tr("Delete")))
    , m_message(new QLabel)
    , m_profiles(new QListWidget)
{
    m_tree->setHeaderHidden(true);
    m_tree->setColumnCount(1);
    m_tree->setExpandsOnDoubleClick(false);
    // A group is renamed in the tree itself: a double-click or F2.
    m_tree->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);

    // Two columns (the owner, 1 December 2026): the tree at full height on the left, the service on the right. Both
    // start with their title and end with a row of buttons, so their tops and bottoms are on one line.
    auto* left = new QVBoxLayout;
    left->addWidget(new QLabel(tr("Services:")));
    left->addWidget(m_tree, 1);
    auto* groupButtons = new QHBoxLayout;
    groupButtons->addWidget(m_addGroup);
    groupButtons->addWidget(m_deleteGroup);
    groupButtons->addStretch(1);
    left->addLayout(groupButtons);

    // The service's box: its fields, then the profiles it is ticked in, which take the rest of the height.
    auto* box = new QGroupBox;
    auto* inBox = new QVBoxLayout(box);
    inBox->addWidget(m_editor);
    inBox->addWidget(new QLabel(tr("In profiles:")));
    m_profiles->setObjectName(QStringLiteral("profiles"));
    m_profiles->setSelectionMode(QAbstractItemView::NoSelection);
    inBox->addWidget(m_profiles, 1);
    m_message->setWordWrap(true);
    m_message->hide();
    inBox->addWidget(m_message);
    auto* serviceButtons = new QHBoxLayout;
    serviceButtons->addWidget(m_new);
    serviceButtons->addStretch(1);
    serviceButtons->addWidget(m_save);
    serviceButtons->addWidget(m_delete);
    inBox->addLayout(serviceButtons);

    auto* right = new QVBoxLayout;
    right->addWidget(new QLabel(tr("Service:")));
    right->addWidget(box, 1);
    auto* fileButtons = new QHBoxLayout;
    auto* importing = new QPushButton(tr("Import..."));
    auto* exporting = new QPushButton(tr("Export..."));
    fileButtons->addWidget(importing);
    fileButtons->addStretch(1);
    fileButtons->addWidget(exporting);
    right->addLayout(fileButtons);

    auto* columns = new QHBoxLayout;
    columns->addLayout(left, 3);
    columns->addLayout(right, 4);
    rows()->addLayout(columns, 1);
    fillHeight();

    connect(m_tree, &QTreeWidget::currentItemChanged, this, &ServicesSection::chosen);
    connect(m_tree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* item) {
        if (!m_building && isGroup(item)) {
            groupRenamed(item);
        }
    });
    // A double-click on a group renames it; on its arrow, or a click on its name, it opens or closes.
    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {
        if (isGroup(item) && item == m_tree->currentItem() && item->childCount() > 0) {
            item->setExpanded(!item->isExpanded());
        }
    });
    // A tick in the profiles list is part of the service's change: Save keeps it.
    connect(m_profiles, &QListWidget::itemChanged, this, [this] {
        if (m_building) {
            return;
        }
        m_dirty = true;
        m_message->clear();
        m_message->hide();
        showButtons();
    });
    // A profile added, renamed or deleted in Settings > Profiles shows here at once; ticks not saved stay.
    connect(m_draft.get(), &ScanSetupDraft::profilesChanged, this, [this] { fillProfiles(m_dirty); });
    connect(m_editor, &ServiceEditor::edited, this, [this] {
        m_dirty = true;
        m_message->clear();
        m_message->hide();
        showButtons();
    });
    connect(m_new, &QPushButton::clicked, this, &ServicesSection::newService);
    connect(m_save, &QPushButton::clicked, this, &ServicesSection::saveService);
    connect(m_delete, &QPushButton::clicked, this, &ServicesSection::deleteService);
    connect(m_addGroup, &QPushButton::clicked, this, &ServicesSection::askAddGroup);
    connect(m_deleteGroup, &QPushButton::clicked, this, &ServicesSection::deleteGroup);
    connect(exporting, &QPushButton::clicked, this, &ServicesSection::askExport);
    connect(importing, &QPushButton::clicked, this, &ServicesSection::askImport);
}

void ServicesSection::selectService(const QString& key)
{
    for (QTreeWidgetItemIterator each(m_tree); *each != nullptr; ++each) {
        if (!isGroup(*each) && keyOf(*each) == key) {
            if ((*each)->parent() != nullptr) {
                (*each)->parent()->setExpanded(true);
            }
            m_tree->setCurrentItem(*each);
            m_tree->scrollToItem(m_tree->currentItem());
            return;
        }
    }
}

QString ServicesSection::keyOf(const QTreeWidgetItem* item) const
{
    return item == nullptr ? QString() : item->data(0, keyRole).toString();
}

bool ServicesSection::isGroup(const QTreeWidgetItem* item) const
{
    return item != nullptr && item->data(0, groupRole).toBool();
}

void ServicesSection::load()
{
    m_draft->load();
    m_dirty = false;
    m_keepOnCancel = false;
    m_message->clear();
    m_message->hide();
    buildTree();
}

void ServicesSection::apply()
{
    m_draft->save();
}

void ServicesSection::showDefaults()
{
    const auto answer = QMessageBox::question(
        this, tr("Services"),
        tr("Put back the predefined services? Your own services and groups, and your changes to the predefined ones, "
           "are lost. OK keeps this; Cancel takes it back."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    m_dirty = false;
    m_draft->setServices(predefinedServiceList());
    buildTree();
}

void ServicesSection::buildTree(const QString& selectKey)
{
    m_building = true;
    // The groups open now stay open.
    QSet<QString> open;
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        if (m_tree->topLevelItem(at)->isExpanded()) {
            open.insert(keyOf(m_tree->topLevelItem(at)));
        }
    }
    m_tree->clear();
    m_newItem = nullptr;
    const ServiceList& list = m_draft->services();
    QTreeWidgetItem* select = nullptr;
    const auto addService = [&](QTreeWidgetItem* parent, const ServiceEntry& service) {
        auto* item = parent != nullptr ? new QTreeWidgetItem(parent, {caption(service)})
                                       : new QTreeWidgetItem(m_tree, {caption(service)});
        item->setData(0, keyRole, service.key);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemNeverHasChildren);
        if (service.key == selectKey) {
            select = item;
        }
    };
    // Groups first, then the services outside any group, as a file manager shows folders and files.
    for (const ServiceGroupEntry& group : list.sortedGroups()) {
        auto* item = new QTreeWidgetItem(m_tree, {group.name});
        item->setData(0, keyRole, group.key);
        item->setData(0, groupRole, true);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);
        item->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
        for (const ServiceEntry& service : list.servicesIn(group.key)) {
            addService(item, service);
        }
        item->setExpanded(open.contains(group.key));
        if (group.key == selectKey) {
            select = item;
        }
    }
    for (const ServiceEntry& service : list.servicesIn({})) {
        addService(nullptr, service);
    }
    if (select != nullptr) {
        m_tree->setCurrentItem(select);
        if (select->parent() != nullptr) {
            select->parent()->setExpanded(true);
        }
        m_tree->scrollToItem(select);
    }
    m_building = false;
    showChosen();
}

void ServicesSection::chosen(QTreeWidgetItem* current, QTreeWidgetItem* previous)
{
    if (m_building) {
        return;
    }
    if (m_dirty) {
        const Answer answer = askAboutEdit();
        if (answer == Answer::Stay) {
            // Back to the row being edited.
            const QSignalBlocker quiet(m_tree);
            m_tree->setCurrentItem(previous);
            return;
        }
        if (answer == Answer::Save) {
            const QString wanted = keyOf(current);
            if (!saveService()) {
                const QSignalBlocker quiet(m_tree);
                m_tree->setCurrentItem(previous);
                return;
            }
            buildTree(wanted);
            return;
        }
        m_dirty = false;
    }
    // A new service left before it was saved is gone.
    if (m_newItem != nullptr && current != m_newItem) {
        QTreeWidgetItem* gone = m_newItem;
        m_newItem = nullptr;
        const QSignalBlocker quiet(m_tree);
        delete gone;
    }
    showChosen();
}

void ServicesSection::showChosen()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    const ServiceEntry* service = current != nullptr && !isGroup(current) ? m_draft->services().service(keyOf(current)) : nullptr;
    if (service != nullptr) {
        m_editor->showService(*service, m_draft->services());
    } else if (current == nullptr || current != m_newItem) {
        m_editor->showNothing(m_draft->services());
    }
    m_dirty = false;
    fillProfiles(false);
    showButtons();
}

void ServicesSection::fillProfiles(bool keepTicks)
{
    // The ticks as shown, to keep those not saved yet.
    QHash<QString, Qt::CheckState> shown;
    for (int at = 0; at < m_profiles->count() && keepTicks; ++at) {
        shown.insert(m_profiles->item(at)->data(Qt::UserRole).toString(), m_profiles->item(at)->checkState());
    }
    const QTreeWidgetItem* current = m_tree->currentItem();
    const bool onService = current != nullptr && !isGroup(current);
    const QString key = current == m_newItem ? QString() : keyOf(current);
    const bool wasBuilding = m_building;
    m_building = true;
    m_profiles->clear();
    for (const ScanProfile& profile : sortedProfiles(m_draft->profiles())) {
        auto* item = new QListWidgetItem(profile.name, m_profiles);
        item->setData(Qt::UserRole, profile.key);
        // All services asks every service: ticked, and nothing to change.
        const bool on = profile.isAllServices() || (!key.isEmpty() && profile.services.contains(key));
        item->setCheckState(shown.value(profile.key, on ? Qt::Checked : Qt::Unchecked));
        item->setFlags(profile.isAllServices() || !onService ? Qt::ItemIsUserCheckable
                                                             : Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        if (profile.isAllServices()) {
            item->setCheckState(Qt::Checked);
        }
    }
    m_profiles->setEnabled(onService);
    m_building = wasBuilding;
}

void ServicesSection::showButtons()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    const bool onService = current != nullptr && !isGroup(current);
    m_deleteGroup->setEnabled(isGroup(current));
    m_save->setEnabled(onService && m_dirty && m_editor->service().problem().isEmpty());
    m_delete->setEnabled(onService);
}

ServicesSection::Answer ServicesSection::askAboutEdit()
{
    const QString name = m_editor->service().name.trimmed();
    QMessageBox ask(QMessageBox::Question, tr("Services"),
                    name.isEmpty() ? tr("Save the new service first?") : tr("Save the changes to \"%1\" first?").arg(name),
                    QMessageBox::NoButton, this);
    // In this order: Discard, Save, Cancel.
    QPushButton* discard = ask.addButton(tr("Discard"), QMessageBox::ActionRole);
    QPushButton* save = ask.addButton(tr("Save"), QMessageBox::ActionRole);
    QPushButton* cancel = ask.addButton(tr("Cancel"), QMessageBox::ActionRole);
    ask.setDefaultButton(save);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() == discard) {
        return Answer::Discard;
    }
    return ask.clickedButton() == save ? Answer::Save : Answer::Stay;
}

bool ServicesSection::finishEditing()
{
    m_keepOnCancel = false;
    if (!m_dirty) {
        return true;
    }
    switch (askAboutEdit()) {
    case Answer::Discard:
        m_dirty = false;
        return true;
    case Answer::Save:
        if (!saveService()) {
            return false;
        }
        m_keepOnCancel = true;
        return true;
    case Answer::Stay:
        break;
    }
    return false;
}

void ServicesSection::newService()
{
    if (m_dirty && askAboutEdit() != Answer::Discard) {
        // Save or stay: what is being edited comes first.
        return;
    }
    m_dirty = false;
    QTreeWidgetItem* current = m_tree->currentItem();
    // The new service goes into the group of what is chosen: that group, or the group of the chosen service.
    QString group;
    if (isGroup(current)) {
        group = keyOf(current);
    } else if (current != nullptr && current->parent() != nullptr) {
        group = keyOf(current->parent());
    }
    if (m_newItem != nullptr) {
        const QSignalBlocker quiet(m_tree);
        delete m_newItem;
        m_newItem = nullptr;
    }
    QTreeWidgetItem* parent = nullptr;
    for (int at = 0; at < m_tree->topLevelItemCount() && !group.isEmpty(); ++at) {
        if (keyOf(m_tree->topLevelItem(at)) == group) {
            parent = m_tree->topLevelItem(at);
        }
    }
    m_building = true;
    m_newItem = parent != nullptr ? new QTreeWidgetItem(parent, {tr("(new service)")})
                                  : new QTreeWidgetItem(m_tree, {tr("(new service)")});
    m_newItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemNeverHasChildren);
    if (parent != nullptr) {
        parent->setExpanded(true);
    }
    m_tree->setCurrentItem(m_newItem);
    m_building = false;
    m_editor->showService({.key = {}, .name = {}, .group = group, .lines = {}, .type = QStringLiteral("generic")},
                          m_draft->services());
    // A new service starts in no profile.
    fillProfiles(false);
    m_editor->focusName();
    showButtons();
}

bool ServicesSection::saveService()
{
    ServiceEntry service = m_editor->service();
    if (!service.problem().isEmpty()) {
        QMessageBox::warning(this, tr("Services"), service.problem());
        return false;
    }
    service.name = service.name.trimmed();
    ServiceList list = m_draft->services();
    if (service.key.isEmpty()) {
        service.key = newServiceKey();
        list.services.append(service);
    } else {
        for (ServiceEntry& each : list.services) {
            if (each.key == service.key) {
                each = service;
            }
        }
    }
    m_dirty = false;
    // The profiles ticked for it, read before the tree is built again.
    QSet<QString> ticked;
    for (int at = 0; at < m_profiles->count(); ++at) {
        if (m_profiles->item(at)->checkState() == Qt::Checked) {
            ticked.insert(m_profiles->item(at)->data(Qt::UserRole).toString());
        }
    }
    m_draft->setServices(list);
    QList<ScanProfile> profiles = m_draft->profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.isAllServices()) {
            continue;
        }
        profile.services.removeAll(service.key);
        if (ticked.contains(profile.key)) {
            profile.services.append(service.key);
        }
    }
    m_draft->setProfiles(profiles);
    buildTree(service.key);
    return true;
}

void ServicesSection::deleteService()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    if (current == nullptr || isGroup(current)) {
        return;
    }
    if (current == m_newItem) {
        m_dirty = false;
        const QSignalBlocker quiet(m_tree);
        delete m_newItem;
        m_newItem = nullptr;
        showChosen();
        return;
    }
    const ServiceEntry* service = m_draft->services().service(keyOf(current));
    if (service == nullptr) {
        return;
    }
    const int using_ = m_draft->setup().profilesUsing(service->key);
    const QString text = using_ == 0 ? tr("Delete the service \"%1\"?").arg(service->name)
                                     : (using_ == 1 ? tr("Delete the service \"%1\"? It is ticked in 1 profile.").arg(service->name)
                                                   : tr("Delete the service \"%1\"? It is ticked in %2 profiles.")
                                                         .arg(service->name)
                                                         .arg(using_));
    if (QMessageBox::question(this, tr("Services"), text,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    ServiceList list = m_draft->services();
    const QString key = service->key;
    list.services.removeIf([&key](const ServiceEntry& each) { return each.key == key; });
    m_dirty = false;
    m_draft->setServices(list);
    buildTree();
}

void ServicesSection::askAddGroup()
{
    if (m_dirty && askAboutEdit() == Answer::Stay) {
        return;
    }
    QMenu menu(this);
    for (const ServiceGroup& group : serviceCatalog()) {
        const ServiceList& list = m_draft->services();
        const int missing = missingPredefined(list, group.key);
        QString text = group.name;
        if (list.group(group.key) != nullptr && missing > 0) {
            text = tr("%1 (%2 missing)").arg(group.name).arg(missing);
        }
        QAction* action = menu.addAction(text, this, [this, key = group.key] { addGroup(key); });
        // A predefined group that is complete has nothing to add.
        action->setEnabled(list.group(group.key) == nullptr || missing > 0);
    }
    menu.addSeparator();
    menu.addAction(tr("New group"), this, [this] { addGroup({}); });
    menu.exec(m_addGroup->mapToGlobal(QPoint(0, m_addGroup->height())));
}

void ServicesSection::addGroup(const QString& key)
{
    m_dirty = false;
    ServiceList list = m_draft->services();
    QString added = key;
    if (key.isEmpty()) {
        added = newServiceKey();
        list.groups.append({.key = added, .name = tr("New group")});
    } else {
        list = withPredefinedGroup(list, key);
    }
    m_draft->setServices(list);
    buildTree(added);
    if (key.isEmpty()) {
        // Ready to type its name.
        m_tree->editItem(m_tree->currentItem());
    }
}

void ServicesSection::groupRenamed(QTreeWidgetItem* item)
{
    ServiceList list = m_draft->services();
    const QString name = item->text(0).trimmed();
    for (ServiceGroupEntry& group : list.groups) {
        if (group.key == keyOf(item)) {
            if (name.isEmpty()) {
                // A group needs a name: the old one stays.
                const QSignalBlocker quiet(m_tree);
                item->setText(0, group.name);
                return;
            }
            group.name = name;
        }
    }
    m_draft->setServices(list);
    buildTree(keyOf(item));
}

void ServicesSection::deleteGroup()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    if (!isGroup(current)) {
        return;
    }
    const QString key = keyOf(current);
    ServiceList list = m_draft->services();
    const qsizetype count = list.servicesIn(key).size();
    QString text = count == 0 ? tr("Delete the group \"%1\"?").arg(current->text(0))
                              : count == 1 ? tr("Delete the group \"%1\" and its service?").arg(current->text(0))
                              : tr("Delete the group \"%1\" and its %2 services?").arg(current->text(0)).arg(count);
    int ticking = 0;
    for (const ScanProfile& profile : m_draft->profiles()) {
        const QList<ServiceEntry> inside = list.servicesIn(key);
        ticking += std::any_of(inside.cbegin(), inside.cend(), [&profile](const ServiceEntry& each) {
            return !profile.isAllServices() && profile.services.contains(each.key);
        }) ? 1 : 0;
    }
    if (ticking > 0) {
        text += QLatin1Char(' ') + (ticking == 1 ? tr("Its services are ticked in 1 profile.")
                                                 : tr("Its services are ticked in %1 profiles.").arg(ticking));
    }
    if (QMessageBox::question(this, tr("Services"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    list.groups.removeIf([&key](const ServiceGroupEntry& each) { return each.key == key; });
    list.services.removeIf([&key](const ServiceEntry& each) { return each.group == key; });
    m_dirty = false;
    m_draft->setServices(list);
    buildTree();
}

QString ServicesSection::exportTo(const QString& path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(scanSetupFile(m_draft->services(), profilesToJson(m_draft->profiles()))) < 0 || !file.commit()) {
        return tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    const qsizetype exported = m_draft->services().services.size();
    m_message->setText(exported == 1 ? tr("1 service exported.") : tr("%1 services exported.").arg(exported));
    m_message->show();
    return {};
}

QString ServicesSection::importFrom(const QString& path, Import how)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    QString why;
    const std::optional<ScanSetupFile> read = readScanSetupFile(file.readAll(), &why);
    if (!read) {
        return why;
    }
    m_dirty = false;
    QHash<QString, QString> renamed;
    m_draft->setServices(how == Import::Replace ? read->services
                                                : addServiceList(m_draft->services(), read->services, &renamed));
    // The file's profiles, ticking the services by the keys they have now.
    if (!read->profiles.isEmpty()) {
        QList<ScanProfile> theirs = profilesFromJson(read->profiles);
        for (ScanProfile& profile : theirs) {
            for (QString& service : profile.services) {
                service = renamed.value(service, service);
            }
        }
        ScanSetup setup{.services = m_draft->services(),
                        .profiles = how == Import::Replace ? theirs : addProfiles(m_draft->profiles(), theirs)};
        setup.forgetGoneServices();
        m_draft->setProfiles(setup.profiles);
    }
    buildTree();
    const qsizetype count = read->services.services.size();
    m_message->setText((count == 1 ? tr("1 service read from the file.") : tr("%1 services read from the file.").arg(count))
                       + QLatin1Char(' ') + tr("OK keeps it; Cancel takes it back."));
    m_message->show();
    return {};
}

void ServicesSection::askExport()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Export services"), QDir::home().filePath(proposedName),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (const QString why = exportTo(path); !why.isEmpty()) {
        QMessageBox::warning(this, tr("Export services"), why);
    }
}

void ServicesSection::askImport()
{
    if (m_dirty && askAboutEdit() == Answer::Stay) {
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, tr("Import services"), QDir::homePath(),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QMessageBox ask(QMessageBox::Question, tr("Import services"), tr("Add to your list, or replace your list?"),
                    QMessageBox::Cancel, this);
    ask.setInformativeText(tr("Add: a service of the same name in the same group replaces yours; the others are "
                              "added. Replace: your list becomes the file's list."));
    QPushButton* add = ask.addButton(tr("Add"), QMessageBox::AcceptRole);
    QPushButton* replace = ask.addButton(tr("Replace"), QMessageBox::DestructiveRole);
    ask.setDefaultButton(add);
    ask.exec();
    if (ask.clickedButton() != add && ask.clickedButton() != replace) {
        return;
    }
    if (const QString why = importFrom(path, ask.clickedButton() == add ? Import::Add : Import::Replace); !why.isEmpty()) {
        QMessageBox::warning(this, tr("Import services"), tr("Nothing was imported. %1").arg(why));
    }
}

} // namespace chrono_ip_scanner
