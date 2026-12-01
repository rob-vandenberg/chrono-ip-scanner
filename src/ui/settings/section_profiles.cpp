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

#include "settings/section_profiles.h"

#include "settings/scan_setup_draft.h"
#include "settings/settings_section_registry.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QEvent>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSaveFile>
#include <QSet>
#include <QStyledItemDelegate>
#include <QTreeWidget>

#include <functional>

// --- Version ------------------------------------------------------------
// section_profiles.cpp 1.0.41

// --- Version history ----------------------------------------------------
// v1.0.41: A "–" box goes On, Off and back to its own ticks; Load profile and Save profile
// v1.0.37: Initial release

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<ProfilesSection> registrar(settings_sections::profiles,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Profiles"), 300);

constexpr int keyRole = Qt::UserRole;
const QString resourcesKey = QStringLiteral("#resources");
const char* const resourceKeys[] = {"#shares", "#netbios-group", "#user", "#date"};

// A group with some of its ticks set shows "–" in its tick box (the style itself draws a filled square).
class SomeTickedDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        if (index.data(Qt::CheckStateRole).toInt() != Qt::PartiallyChecked) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        QStyleOptionViewItem shown = option;
        initStyleOption(&shown, index);
        shown.checkState = Qt::Unchecked;
        const QWidget* widget = shown.widget;
        QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &shown, painter, widget);
        const QRect box = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &shown, widget);
        QRect dash(0, 0, std::max(box.width() / 2, 3), std::max(box.height() / 7, 2));
        dash.moveCenter(box.center());
        painter->fillRect(dash, shown.palette.text());
    }

    // A click on a group's tick box, or Space on it, goes to the section, which knows the ticks it had (the owner,
    // 1 December 2026); a service's box ticks as usual.
    std::function<void(const QModelIndex&)> groupTicked;

    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option,
                     const QModelIndex& index) override
    {
        const Qt::ItemFlags flags = index.flags();
        if (!groupTicked || !index.model()->hasChildren(index) || !(flags & Qt::ItemIsUserCheckable)
            || !(flags & Qt::ItemIsEnabled)) {
            return QStyledItemDelegate::editorEvent(event, model, option, index);
        }
        const QEvent::Type type = event->type();
        if (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease
            || type == QEvent::MouseButtonDblClick) {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            QStyleOptionViewItem shown = option;
            initStyleOption(&shown, index);
            const QWidget* widget = shown.widget;
            const QStyle* style = widget != nullptr ? widget->style() : QApplication::style();
            const QRect box = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &shown, widget);
            if (mouse->button() != Qt::LeftButton || !box.contains(mouse->position().toPoint())) {
                return false;
            }
            if (type == QEvent::MouseButtonRelease) {
                groupTicked(index);
            }
            return true;
        }
        if (type == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent*>(event)->key();
            if (key == Qt::Key_Space || key == Qt::Key_Select) {
                groupTicked(index);
                return true;
            }
        }
        return false;
    }
};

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

ProfilesSection::ProfilesSection(const SettingsContext& context)
    : m_draft(ScanSetupDraft::shared(context.settings))
    , m_settings(context.settings)
    , m_choice(new QComboBox)
    , m_new(new QPushButton(tr("New...")))
    , m_rename(new QPushButton(tr("Rename...")))
    , m_delete(new QPushButton(tr("Delete")))
    , m_search(new QLineEdit)
    , m_load(new QPushButton(tr("Load profile...")))
    , m_save(new QPushButton(tr("Save profile...")))
    , m_tree(new QTreeWidget)
    , m_note(new QLabel)
{
    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("Profile:")));
    top->addWidget(m_choice, 1);
    top->addWidget(m_new);
    top->addWidget(m_rename);
    top->addWidget(m_delete);
    rows()->addLayout(top);
    m_search->setPlaceholderText(tr("Search"));
    m_search->setClearButtonEnabled(true);
    // Search is as wide as what is left beside Load profile... and Save profile..., not the whole row (the owner).
    auto* searchRow = new QHBoxLayout;
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_load);
    searchRow->addWidget(m_save);
    rows()->addLayout(searchRow);
    m_tree->setHeaderHidden(true);
    m_tree->setColumnCount(1);
    m_tree->setExpandsOnDoubleClick(false);
    m_tree->setSelectionMode(QAbstractItemView::NoSelection);
    auto* delegate = new SomeTickedDelegate(m_tree);
    delegate->groupTicked = [this](const QModelIndex& index) { tickGroup(m_tree->itemFromIndex(index)); };
    m_tree->setItemDelegate(delegate);
    rows()->addWidget(m_tree, 1);
    m_note->setWordWrap(true);
    rows()->addWidget(m_note);
    fillHeight();

    connect(m_choice, &QComboBox::activated, this, [this] { showProfile(m_choice->currentData().toString()); });
    connect(m_new, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const QString name = QInputDialog::getText(this, tr("New profile"), tr("Name of the new profile:"),
                                                   QLineEdit::Normal, QString(), &ok);
        if (ok) {
            if (const QString why = addProfile(name); !why.isEmpty()) {
                QMessageBox::warning(this, tr("New profile"), why);
            }
        }
    });
    connect(m_rename, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const QString name = QInputDialog::getText(this, tr("Rename profile"), tr("New name of the profile:"),
                                                   QLineEdit::Normal, m_choice->currentText(), &ok);
        if (ok) {
            if (const QString why = renameProfile(name); !why.isEmpty()) {
                QMessageBox::warning(this, tr("Rename profile"), why);
            }
        }
    });
    connect(m_delete, &QPushButton::clicked, this, &ProfilesSection::deleteProfile);
    connect(m_save, &QPushButton::clicked, this, [this] {
        const ScanProfile* profile = m_draft->setup().profile(shownProfile());
        // The profile's name as the file's name; a slash in it would make it a folder.
        const QString proposed = profile != nullptr ? QString(profile->name).replace(QLatin1Char('/'), QLatin1Char('-'))
                                                          + QStringLiteral(".json")
                                                    : QString();
        const QString path = QFileDialog::getSaveFileName(this, tr("Save profile"), QDir::home().filePath(proposed),
                                                          tr("JSON files (*.json)"));
        if (path.isEmpty()) {
            return;
        }
        if (const QString why = saveProfileTo(path); !why.isEmpty()) {
            QMessageBox::warning(this, tr("Save profile"), why);
        }
    });
    connect(m_load, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tr("Load profile"), QDir::homePath(),
                                                          tr("JSON files (*.json)"));
        if (path.isEmpty()) {
            return;
        }
        if (const QString why = loadProfileFrom(path); !why.isEmpty()) {
            QMessageBox::warning(this, tr("Load profile"), tr("Nothing was loaded. %1").arg(why));
        }
    });
    connect(m_search, &QLineEdit::textChanged, this, &ProfilesSection::search);
    connect(m_tree, &QTreeWidget::itemChanged, this, [this] {
        m_tickChanged = true;
        if (!m_building) {
            ticked();
        }
    });
    // A click on a group's name opens or closes it; a click on its tick only ticks.
    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {
        if (item->childCount() > 0 && !m_tickChanged) {
            item->setExpanded(!item->isExpanded());
        }
        m_tickChanged = false;
    });
    m_tree->viewport()->installEventFilter(this);
    connect(m_draft.get(), &ScanSetupDraft::servicesChanged, this, &ProfilesSection::buildTree);
    connect(m_draft.get(), &ScanSetupDraft::profilesChanged, this, [this] { fillChoice(shownProfile()); });
}

bool ProfilesSection::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::MouseButtonPress) {
        return SettingsSection::eventFilter(watched, event);
    }
    if (watched == m_tree->viewport()) {
        m_tickChanged = false;
    }
    // A press anywhere but on the group whose ticks are kept forgets them: a press on any part of the program comes
    // here while they are kept. The window gets every press first; the widget pressed is what counts.
    if (!m_cycleGroup.isEmpty() && qobject_cast<QWidget*>(watched) != nullptr) {
        const QTreeWidgetItem* item = watched == m_tree->viewport()
                                          ? m_tree->itemAt(static_cast<QMouseEvent*>(event)->position().toPoint())
                                          : nullptr;
        if (item == nullptr || item->data(0, keyRole).toString() != m_cycleGroup) {
            forgetCycle();
        }
    }
    return SettingsSection::eventFilter(watched, event);
}

void ProfilesSection::tickGroup(QTreeWidgetItem* group)
{
    if (group == nullptr || group->childCount() == 0) {
        return;
    }
    const QString key = group->data(0, keyRole).toString();
    if (key != m_cycleGroup) {
        forgetCycle();
    }
    // A group with some ticks goes On, Off, and back to those ticks, round and round until something else is
    // clicked; a group that was On or Off only goes On and Off (the owner, 1 December 2026).
    Qt::CheckState next = Qt::Checked;
    if (group->checkState(0) == Qt::PartiallyChecked) {
        m_cycleGroup = key;
        m_cycleTicks.clear();
        for (int at = 0; at < group->childCount(); ++at) {
            m_cycleTicks.insert(group->child(at)->data(0, keyRole).toString(), group->child(at)->checkState(0));
        }
        qApp->installEventFilter(this);
    } else if (group->checkState(0) == Qt::Checked) {
        next = Qt::Unchecked;
    } else if (!m_cycleGroup.isEmpty()) {
        next = Qt::PartiallyChecked;
    }
    m_building = true;
    for (int at = 0; at < group->childCount(); ++at) {
        QTreeWidgetItem* item = group->child(at);
        item->setCheckState(0, next == Qt::PartiallyChecked
                                   ? m_cycleTicks.value(item->data(0, keyRole).toString(), Qt::Unchecked)
                                   : next);
    }
    m_building = false;
    m_tickChanged = true;
    ticked();
}

void ProfilesSection::forgetCycle()
{
    if (!m_cycleGroup.isEmpty()) {
        qApp->removeEventFilter(this);
    }
    m_cycleGroup.clear();
    m_cycleTicks.clear();
}

void ProfilesSection::load()
{
    m_draft->load();
    fillChoice(chosenProfileKey(m_settings));
}

void ProfilesSection::apply()
{
    m_draft->save();
}

void ProfilesSection::showDefaults()
{
    QList<ScanProfile> profiles = m_draft->profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.isDefault()) {
            const QString name = profile.name;
            profile = defaultProfile();
            profile.name = name;
        }
    }
    m_draft->setProfiles(profiles);
    showProfile(defaultProfileKey);
}

QString ProfilesSection::shownProfile() const
{
    return m_choice->currentData().toString();
}

void ProfilesSection::fillChoice(const QString& select)
{
    m_choice->clear();
    for (const ScanProfile& profile : sortedProfiles(m_draft->profiles())) {
        m_choice->addItem(profile.name, profile.key);
    }
    const int at = m_choice->findData(select);
    m_choice->setCurrentIndex(at >= 0 ? at : m_choice->findData(defaultProfileKey));
    buildTree();
}

void ProfilesSection::showProfile(const QString& key)
{
    const int at = m_choice->findData(key);
    if (at >= 0) {
        m_choice->setCurrentIndex(at);
    }
    buildTree();
}

void ProfilesSection::buildTree()
{
    forgetCycle();
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    m_building = true;
    QSet<QString> open;
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        if (m_tree->topLevelItem(at)->isExpanded()) {
            open.insert(m_tree->topLevelItem(at)->data(0, keyRole).toString());
        }
    }
    m_tree->clear();
    if (profile == nullptr) {
        m_building = false;
        showButtons();
        return;
    }
    const bool all = profile->isAllServices();
    const auto tick = [](QTreeWidgetItem* item, bool on) { item->setCheckState(0, on ? Qt::Checked : Qt::Unchecked); };
    const auto groupItem = [this, &open](const QString& key, const QString& name) {
        auto* item = new QTreeWidgetItem(m_tree, {name});
        item->setData(0, keyRole, key);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
        item->setExpanded(open.contains(key));
        return item;
    };
    const auto serviceItem = [&](QTreeWidgetItem* parent, const QString& key, const QString& text, bool on) {
        auto* item = parent != nullptr ? new QTreeWidgetItem(parent, {text}) : new QTreeWidgetItem(m_tree, {text});
        item->setData(0, keyRole, key);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemNeverHasChildren);
        tick(item, on);
        return item;
    };
    // The Windows resources first: they are no services and are always there.
    QTreeWidgetItem* resources = groupItem(resourcesKey, tr("Windows resources"));
    const QString resourceNames[] = {tr("Shared folders and printers"), tr("NetBIOS group"), tr("Active user name"),
                                     tr("Date, time, time zone")};
    const bool resourceTicks[] = {profile->shares, profile->netbiosGroup, profile->user, profile->date};
    for (int at = 0; at < 4; ++at) {
        serviceItem(resources, QLatin1String(resourceKeys[at]), resourceNames[at], resourceTicks[at]);
    }
    const ServiceList& list = m_draft->services();
    for (const ServiceGroupEntry& group : list.sortedGroups()) {
        QTreeWidgetItem* item = groupItem(group.key, group.name);
        for (const ServiceEntry& service : list.servicesIn(group.key)) {
            serviceItem(item, service.key, caption(service), all || profile->services.contains(service.key));
        }
        if (item->childCount() == 0) {
            // A group without services has nothing to tick.
            item->setFlags(Qt::ItemIsEnabled);
        }
    }
    for (const ServiceEntry& service : list.servicesIn({})) {
        serviceItem(nullptr, service.key, caption(service), all || profile->services.contains(service.key));
    }
    // All services ticks every service, always: nothing to change but the resources.
    for (int at = 1; at < m_tree->topLevelItemCount() && all; ++at) {
        m_tree->topLevelItem(at)->setDisabled(true);
    }
    m_note->setText(all ? tr("All services asks every service in Settings > Services. Only the Windows resources can "
                             "be changed here.")
                        : QString());
    m_note->setVisible(all);
    m_building = false;
    search(m_search->text());
    showButtons();
}

void ProfilesSection::ticked()
{
    QList<ScanProfile> profiles = m_draft->profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.key != shownProfile()) {
            continue;
        }
        QStringList services;
        for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
            QTreeWidgetItem* top = m_tree->topLevelItem(at);
            // A group's ticks are its services'; a service outside any group is its own.
            QList<QTreeWidgetItem*> items;
            for (int child = 0; child < top->childCount(); ++child) {
                items.append(top->child(child));
            }
            if (top->childCount() == 0 && (top->flags() & Qt::ItemIsUserCheckable)) {
                items.append(top);
            }
            for (QTreeWidgetItem* item : items) {
                const QString key = item->data(0, keyRole).toString();
                const bool on = item->checkState(0) == Qt::Checked;
                if (key == QLatin1String(resourceKeys[0])) {
                    profile.shares = on;
                } else if (key == QLatin1String(resourceKeys[1])) {
                    profile.netbiosGroup = on;
                } else if (key == QLatin1String(resourceKeys[2])) {
                    profile.user = on;
                } else if (key == QLatin1String(resourceKeys[3])) {
                    profile.date = on;
                } else if (on && !key.isEmpty()) {
                    services.append(key);
                }
            }
        }
        if (!profile.isAllServices()) {
            profile.services = services;
        }
    }
    // The tree stays as it is: only what it shows is kept.
    const QSignalBlocker quiet(m_draft.get());
    m_draft->setProfiles(profiles);
}

void ProfilesSection::search(const QString& text)
{
    forgetCycle();
    const QString wanted = text.trimmed();
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* top = m_tree->topLevelItem(at);
        if (top->childCount() == 0) {
            top->setHidden(!wanted.isEmpty() && !top->text(0).contains(wanted, Qt::CaseInsensitive));
            continue;
        }
        const bool groupMatches = top->text(0).contains(wanted, Qt::CaseInsensitive);
        bool anyShown = false;
        for (int child = 0; child < top->childCount(); ++child) {
            QTreeWidgetItem* item = top->child(child);
            const bool shown = wanted.isEmpty() || groupMatches || item->text(0).contains(wanted, Qt::CaseInsensitive);
            item->setHidden(!shown);
            anyShown = anyShown || shown;
        }
        top->setHidden(!anyShown);
        if (!wanted.isEmpty()) {
            top->setExpanded(anyShown);
        }
    }
}

void ProfilesSection::showButtons()
{
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    const bool fixed = profile == nullptr || profile->isDefault() || profile->isAllServices();
    m_rename->setEnabled(!fixed);
    m_delete->setEnabled(!fixed);
}

QString ProfilesSection::nameProblem(const QString& name, const QString& except) const
{
    if (name.trimmed().isEmpty()) {
        return tr("Give the profile a name.");
    }
    for (const ScanProfile& profile : m_draft->profiles()) {
        if (profile.key != except && profile.name.compare(name.trimmed(), Qt::CaseInsensitive) == 0) {
            return tr("There is a profile \"%1\" already.").arg(profile.name);
        }
    }
    return {};
}

QString ProfilesSection::addProfile(const QString& name)
{
    if (const QString why = nameProblem(name, {}); !why.isEmpty()) {
        return why;
    }
    const ScanProfile* shown = m_draft->setup().profile(shownProfile());
    ScanProfile profile = shown != nullptr ? *shown : defaultProfile();
    if (profile.isAllServices()) {
        // A copy of All services ticks what it asks: every service there is now.
        profile.services.clear();
        for (const ServiceEntry& service : m_draft->services().services) {
            profile.services.append(service.key);
        }
    }
    profile.key = newServiceKey();
    profile.name = name.trimmed();
    QList<ScanProfile> profiles = m_draft->profiles();
    profiles.append(profile);
    m_draft->setProfiles(profiles);
    showProfile(profile.key);
    return {};
}

QString ProfilesSection::renameProfile(const QString& name)
{
    const QString key = shownProfile();
    if (const QString why = nameProblem(name, key); !why.isEmpty()) {
        return why;
    }
    QList<ScanProfile> profiles = m_draft->profiles();
    for (ScanProfile& profile : profiles) {
        if (profile.key == key && !profile.isDefault() && !profile.isAllServices()) {
            profile.name = name.trimmed();
        }
    }
    m_draft->setProfiles(profiles);
    showProfile(key);
    return {};
}

void ProfilesSection::deleteProfile()
{
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    if (profile == nullptr || profile->isDefault() || profile->isAllServices()) {
        return;
    }
    if (QMessageBox::question(this, tr("Profiles"), tr("Delete the profile \"%1\"?").arg(profile->name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    const QString key = profile->key;
    QList<ScanProfile> profiles = m_draft->profiles();
    profiles.removeIf([&key](const ScanProfile& each) { return each.key == key; });
    m_draft->setProfiles(profiles);
    showProfile(defaultProfileKey);
}

QString ProfilesSection::saveProfileTo(const QString& path)
{
    const ScanProfile* profile = m_draft->setup().profile(shownProfile());
    if (profile == nullptr) {
        return {};
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(profileFile(*profile, m_draft->services())) < 0
        || !file.commit()) {
        return tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    return {};
}

QString ProfilesSection::loadProfileFrom(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    QString why;
    const std::optional<ProfileFile> read = readProfileFile(file.readAll(), &why);
    if (!read) {
        return why;
    }
    // A profile of the same name is replaced only when the person says so.
    QStringList taken;
    for (const ScanProfile& loaded : read->profiles) {
        for (const ScanProfile& mine : m_draft->profiles()) {
            if (mine.name.compare(loaded.name, Qt::CaseInsensitive) == 0) {
                taken.append(mine.name);
            }
        }
    }
    if (!taken.isEmpty()) {
        const QString question = taken.size() == 1
                                     ? tr("A profile named \"%1\" already exists. Replace it?").arg(taken.first())
                                     : tr("The profiles %1 already exist. Replace them?")
                                           .arg(QStringLiteral("\"%1\"").arg(taken.join(QStringLiteral("\", \""))));
        QMessageBox ask(QMessageBox::Question, tr("Load profile"), question, QMessageBox::Cancel, this);
        QPushButton* replace = ask.addButton(tr("Replace"), QMessageBox::AcceptRole);
        ask.setDefaultButton(replace);
        ask.exec();
        if (ask.clickedButton() != replace) {
            return {};
        }
    }
    const qsizetype before = m_draft->services().services.size();
    QString first;
    const ScanSetup loaded = loadProfiles(m_draft->setup(), *read, &first);
    const qsizetype added = loaded.services.services.size() - before;
    m_draft->setServices(loaded.services);
    m_draft->setProfiles(loaded.profiles);
    showProfile(first);
    const QString services = added == 0   ? QString()
                             : added == 1 ? tr("1 service was added to Settings > Services.")
                                          : tr("%1 services were added to Settings > Services.").arg(added);
    m_note->setText(tr("Profile loaded.") + QLatin1Char(' ') + (services.isEmpty() ? QString() : services + QLatin1Char(' '))
                    + tr("OK keeps it; Cancel takes it back."));
    m_note->show();
    return {};
}

} // namespace chrono_ip_scanner
