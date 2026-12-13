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

#include "settings/app_link_window.h"

#include "file_dialogs.h"
#include "device_tools.h"
#include "settings/program_scale.h"
#include "service_type.h"
#include "window_spacing.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// app_link_window.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: A window: minimize, maximize and close (changelist DF)
// v1.5.131: Every file dialog is Qt's own, with the program's icons (changelist CO)
// v1.3.115: The example uses a documentation address (192.0.2.20)
// v1.3.114: Initial release: the window that adds or edits an app link (changelist BZ, topic Q195)

namespace chrono_ip_scanner {

namespace {

constexpr int typeRole = Qt::UserRole;
constexpr int serviceRole = Qt::UserRole + 1;

// An argument as a person would type it: in quotes when it holds a space.
QString shownArgument(const QString& argument)
{
    return argument.contains(QLatin1Char(' ')) || argument.isEmpty() ? QLatin1Char('"') + argument + QLatin1Char('"')
                                                                     : argument;
}

} // namespace

AppLinkWindow::AppLinkWindow(const AppLink& link, const ServiceList& services, QWidget* parent)
    : QDialog(parent)
    , m_link(link)
    , m_services(services)
    , m_name(new QLineEdit(link.name))
    , m_ownProgram(new QRadioButton(tr("This program")))
    , m_associated(new QRadioButton(tr("The operating system's associated application")))
    , m_programRows(new QWidget)
    , m_program(new QLineEdit(link.program))
    , m_options(new QLineEdit(link.options))
    , m_terminal(new QCheckBox(tr("Run in a terminal")))
    , m_example(new QLabel)
    , m_tree(new QTreeWidget)
{
    setWindowTitle(link.key.isEmpty() ? tr("Add application") : tr("Edit application"));
    // A window, its content of variable length: minimize, maximize and close (application-requirements.md, 2.1).
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    m_name->setObjectName(QStringLiteral("name"));
    m_ownProgram->setObjectName(QStringLiteral("own-program"));
    m_associated->setObjectName(QStringLiteral("associated"));
    m_program->setObjectName(QStringLiteral("program"));
    m_options->setObjectName(QStringLiteral("options"));
    m_terminal->setObjectName(QStringLiteral("terminal"));
    m_example->setObjectName(QStringLiteral("example"));
    m_tree->setObjectName(QStringLiteral("services"));
    m_terminal->setChecked(link.inTerminal);
    m_associated->setChecked(link.associated);
    m_ownProgram->setChecked(!link.associated);
    m_example->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_example->setWordWrap(true);
    m_example->setForegroundRole(QPalette::PlaceholderText);

    auto* layout = new QVBoxLayout(this);
    auto* top = new QHBoxLayout;
    layout->addLayout(top, 1);
    auto* left = new QVBoxLayout;
    top->addLayout(left, 1);
    auto* nameRow = new QFormLayout;
    nameRow->addRow(tr("Name:"), m_name);
    left->addLayout(nameRow);
    left->addWidget(m_ownProgram);
    left->addWidget(m_associated);

    // The program's rows, hidden while the desktop's own program is chosen.
    auto* programForm = new QFormLayout(m_programRows);
    programForm->setContentsMargins(0, 0, 0, 0);
    auto* programRow = new QHBoxLayout;
    auto* choose = new QPushButton(QStringLiteral("..."));
    choose->setObjectName(QStringLiteral("choose-program"));
    choose->setToolTip(tr("Choose the program"));
    programRow->addWidget(m_program, 1);
    programRow->addWidget(choose);
    programForm->addRow(tr("Program:"), programRow);
    programForm->addRow(tr("Options:"), m_options);
    // A button per value: a click puts it in the options at the cursor (the owner, item 8).
    auto* values = new QWidget;
    auto* valueRows = new QGridLayout(values);
    valueRows->setContentsMargins(0, 0, 0, 0);
    valueRows->setSpacing(scaledSize(4));
    const int perRow = 5;
    for (qsizetype at = 0; at < appValueNames().size(); ++at) {
        const QString text = QLatin1Char('{') + appValueNames().at(at) + QLatin1Char('}');
        auto* button = new QPushButton(text);
        button->setObjectName(QStringLiteral("value-") + appValueNames().at(at));
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, text] {
            m_options->insert(text);
            m_options->setFocus();
        });
        valueRows->addWidget(button, static_cast<int>(at / perRow), static_cast<int>(at % perRow));
    }
    programForm->addRow(QString(), values);
    programForm->addRow(QString(), m_terminal);
    left->addWidget(m_programRows);
    auto* exampleRow = new QFormLayout;
    exampleRow->addRow(tr("Example:"), m_example);
    left->addLayout(exampleRow);
    left->addStretch(1);

    // The services it opens, under their service types, as "Used in these profiles" (the owner, Q200).
    auto* right = new QVBoxLayout;
    right->addWidget(new QLabel(tr("Opens these services:")));
    m_tree->setHeaderHidden(true);
    m_tree->setSelectionMode(QAbstractItemView::NoSelection);
    right->addWidget(m_tree, 1);
    top->addLayout(right);
    whenScaled(m_tree, [this] { m_tree->setFixedWidth(scaledSize(240)); });
    buildTree(link);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    layout->addWidget(buttons);
    applySpacingStandard(layout);

    connect(choose, &QPushButton::clicked, this, [this] {
        const QString program = chooseFileToOpen(this, tr("Choose the program"), QStringLiteral("/usr/bin"));
        if (!program.isEmpty()) {
            m_program->setText(program);
        }
    });
    for (QLineEdit* field : {m_name, m_program, m_options}) {
        connect(field, &QLineEdit::textChanged, this, [this] {
            showExample();
            showOk();
        });
    }
    connect(m_associated, &QRadioButton::toggled, this, [this] {
        m_programRows->setVisible(!m_associated->isChecked());
        showExample();
        showOk();
    });
    connect(m_tree, &QTreeWidget::itemChanged, this, [this] {
        showChoice();
        showExample();
        showOk();
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    m_programRows->setVisible(!m_associated->isChecked());
    showChoice();
    showExample();
    showOk();
    resize(scaledSize(720), sizeHint().height());
    m_name->setFocus();
}

void AppLinkWindow::buildTree(const AppLink& link)
{
    // Every service type with a named service, and every type the link ticks whole; sorted by name.
    QList<const ServiceType*> types;
    for (const ServiceType& type : serviceTypes()) {
        const bool named = std::any_of(m_services.services.cbegin(), m_services.services.cend(),
                                       [&type](const ServiceEntry& entry) { return entry.type == type.key; });
        if (named || link.types.contains(type.key)) {
            types.append(&type);
        }
    }
    std::sort(types.begin(), types.end(), [](const ServiceType* one, const ServiceType* other) {
        return QString::localeAwareCompare(typeName(one->key), typeName(other->key)) < 0;
    });
    const QSignalBlocker quiet(m_tree);
    for (const ServiceType* type : types) {
        auto* branch = new QTreeWidgetItem(m_tree, {typeName(type->key)});
        branch->setData(0, typeRole, type->key);
        QList<ServiceEntry> named;
        for (const ServiceEntry& entry : m_services.services) {
            if (entry.type == type->key) {
                named.append(entry);
            }
        }
        std::sort(named.begin(), named.end(), [](const ServiceEntry& one, const ServiceEntry& other) {
            return QString::localeAwareCompare(one.name, other.name) < 0;
        });
        for (const ServiceEntry& entry : named) {
            auto* item = new QTreeWidgetItem(branch, {entry.name});
            item->setData(0, serviceRole, entry.key);
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
            item->setCheckState(0, link.services.contains(entry.key) ? Qt::Checked : Qt::Unchecked);
        }
        // The branch's tick ticks everything in it; half ticked when only some are (the owner, Q200).
        branch->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable
                         | (branch->childCount() > 0 ? Qt::ItemIsAutoTristate : Qt::NoItemFlags));
        if (branch->childCount() == 0) {
            branch->setCheckState(0, link.types.contains(type->key) ? Qt::Checked : Qt::Unchecked);
        } else if (link.types.contains(type->key)) {
            branch->setCheckState(0, Qt::Checked);
        }
        // A branch with something ticked in it stands open.
        branch->setExpanded(branch->checkState(0) == Qt::PartiallyChecked);
    }
}

void AppLinkWindow::readTicks(QStringList& types, QStringList& services) const
{
    for (int at = 0; at < m_tree->topLevelItemCount(); ++at) {
        const QTreeWidgetItem* branch = m_tree->topLevelItem(at);
        if (branch->checkState(0) == Qt::Checked) {
            // A whole type: also the services of that type added later (changelist BZ, item 1.C).
            types.append(branch->data(0, typeRole).toString());
            continue;
        }
        for (int child = 0; child < branch->childCount(); ++child) {
            if (branch->child(child)->checkState(0) == Qt::Checked) {
                services.append(branch->child(child)->data(0, serviceRole).toString());
            }
        }
    }
}

AppLink AppLinkWindow::link() const
{
    AppLink link = m_link;
    link.name = m_name->text().trimmed();
    link.associated = m_associated->isChecked() && !m_associated->isHidden();
    link.program = m_program->text().trimmed();
    link.options = m_options->text().trimmed();
    link.inTerminal = m_terminal->isChecked();
    link.types.clear();
    link.services.clear();
    readTicks(link.types, link.services);
    return link;
}

void AppLinkWindow::showChoice()
{
    QStringList types;
    QStringList services;
    readTicks(types, services);
    bool offered = !types.isEmpty() || !services.isEmpty();
    for (const QString& type : types) {
        offered = offered && hasAssociatedApplication(type);
    }
    for (const QString& key : services) {
        const ServiceEntry* entry = m_services.service(key);
        offered = offered && entry != nullptr && hasAssociatedApplication(entry->type);
    }
    // Not offered: not shown at all, never greyed (the owner, Q202); the link then has a program of its own.
    if (!offered && m_associated->isChecked()) {
        m_ownProgram->setChecked(true);
    }
    m_ownProgram->setHidden(!offered);
    m_associated->setHidden(!offered);
}

void AppLinkWindow::showExample()
{
    // The command line with made-up values (a documentation address), as it will be once filled in (the owner, item 9).
    QStringList types;
    QStringList services;
    readTicks(types, services);
    Device device;
    device.address = QHostAddress(QStringLiteral("192.0.2.20"));
    device.name = QStringLiteral("nas");
    device.mac = QStringLiteral("00:11:22:33:44:55");
    device.manufacturer = QStringLiteral("Example Ltd");
    device.netbiosGroup = QStringLiteral("WORKGROUP");
    device.user = QStringLiteral("admin");
    DeviceService service;
    const ServiceEntry* entry = services.isEmpty() ? nullptr : m_services.service(services.first());
    if (entry != nullptr) {
        service.name = entry->name;
        service.kind = serviceType(entry->type).kind;
        service.port = entry->lowestPort();
    } else if (!types.isEmpty()) {
        const ServiceType& type = serviceType(types.first());
        service.name = type.name;
        service.kind = type.kind;
        service.port = type.port;
    }
    const QHash<QString, QString> values = appValues(device, service);
    if (m_associated->isChecked() && !m_associated->isHidden()) {
        m_example->setText(values.value(QStringLiteral("url")));
        return;
    }
    QStringList shown = {shownArgument(m_program->text().trimmed())};
    for (const QString& argument : fillOptions(m_options->text(), values)) {
        shown.append(shownArgument(argument));
    }
    m_example->setText(shown.join(QLatin1Char(' ')));
}

void AppLinkWindow::showOk()
{
    const bool associated = m_associated->isChecked() && !m_associated->isHidden();
    m_ok->setEnabled(!m_name->text().trimmed().isEmpty() && (associated || !m_program->text().trimmed().isEmpty()));
}

} // namespace chrono_ip_scanner
