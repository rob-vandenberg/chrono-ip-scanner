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

#include "settings/settings_section_registry.h"

#include <QApplication>
#include <QEvent>
#include <QLineEdit>
#include <QPainter>
#include <QSettings>
#include <QStyledItemDelegate>
#include <QTreeWidget>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_services.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<ServicesSection> registrar(settings_sections::services,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Services"), 310);

constexpr int serviceRole = Qt::UserRole;

// A group with some of its services ticked shows "–" in its tick box (the style itself draws a filled square).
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
};

} // namespace

ServicesSection::ServicesSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_search(new QLineEdit)
    , m_tree(new QTreeWidget)
{
    m_search->setPlaceholderText(tr("Search"));
    m_search->setClearButtonEnabled(true);
    rows()->addWidget(m_search);

    m_tree->setHeaderHidden(true);
    m_tree->setColumnCount(1);
    m_tree->setExpandsOnDoubleClick(false);
    m_tree->setSelectionMode(QAbstractItemView::NoSelection);
    m_tree->setFocusPolicy(Qt::StrongFocus);
    m_tree->setItemDelegate(new SomeTickedDelegate(m_tree));
    for (const ServiceGroup& group : serviceCatalog()) {
        auto* groupItem = new QTreeWidgetItem(m_tree, {group.name});
        // All its services ticked, none, or some ("–"); a tick on it ticks them all.
        groupItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
        for (const CatalogService& service : group.services) {
            auto* item = new QTreeWidgetItem(groupItem, {catalogCaption(service)});
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemNeverHasChildren);
            item->setData(0, serviceRole, static_cast<int>(m_services.size()));
            item->setCheckState(0, Qt::Unchecked);
            m_services.append(&service);
        }
    }
    rows()->addWidget(m_tree, 1);
    fillHeight();

    connect(m_search, &QLineEdit::textChanged, this, &ServicesSection::search);
    connect(m_tree, &QTreeWidget::itemChanged, this, [this] { m_tickChanged = true; });
    connect(m_tree, &QTreeWidget::itemClicked, this, &ServicesSection::clicked);
    m_tree->viewport()->installEventFilter(this);
}

bool ServicesSection::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_tree->viewport() && event->type() == QEvent::MouseButtonPress) {
        m_tickChanged = false;
    }
    return SettingsSection::eventFilter(watched, event);
}

void ServicesSection::clicked(QTreeWidgetItem* item)
{
    // A click on a group's name opens or closes it; a click on its tick only ticks.
    if (item->childCount() > 0 && !m_tickChanged) {
        item->setExpanded(!item->isExpanded());
    }
    m_tickChanged = false;
}

void ServicesSection::search(const QString& text)
{
    const QString wanted = text.trimmed();
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* group = m_tree->topLevelItem(at);
        const bool groupMatches = group->text(0).contains(wanted, Qt::CaseInsensitive);
        bool anyShown = false;
        for (int child = 0; child < group->childCount(); ++child) {
            QTreeWidgetItem* item = group->child(child);
            const bool shown = wanted.isEmpty() || groupMatches || item->text(0).contains(wanted, Qt::CaseInsensitive);
            item->setHidden(!shown);
            anyShown = anyShown || shown;
        }
        group->setHidden(!anyShown);
        group->setExpanded(!wanted.isEmpty() && anyShown);
    }
}

template <typename Tick>
void ServicesSection::tickEach(Tick tick)
{
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* group = m_tree->topLevelItem(at);
        for (int child = 0; child < group->childCount(); ++child) {
            QTreeWidgetItem* item = group->child(child);
            tick(item, *m_services.at(item->data(0, serviceRole).toInt()));
        }
    }
}

void ServicesSection::load()
{
    tickEach([this](QTreeWidgetItem* item, const CatalogService& service) {
        item->setCheckState(0, isTicked(m_settings, service) ? Qt::Checked : Qt::Unchecked);
    });
}

void ServicesSection::apply()
{
    tickEach([this](QTreeWidgetItem* item, const CatalogService& service) {
        m_settings.setValue(catalogKey(service), item->checkState(0) == Qt::Checked);
        // Its tick from Settings > Resources before 1.0.32 has done its work.
        if (!service.formerKey.isEmpty()) {
            m_settings.remove(service.formerKey);
        }
    });
}

void ServicesSection::showDefaults()
{
    tickEach([](QTreeWidgetItem* item, const CatalogService& service) {
        item->setCheckState(0, service.byDefault ? Qt::Checked : Qt::Unchecked);
    });
}

} // namespace chrono_ip_scanner
