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

#include "settings/section_fingerprints.h"

#include "service_list.h"
#include "window_place.h"
#include "settings/fingerprint_window.h"
#include "settings/info_pane.h"
#include "toolbar_icon.h"
#include "settings/program_scale.h"
#include "settings/round_button.h"
#include "settings/scan_setup_draft.h"
#include "default_data.h"
#include "service_type.h"
#include "settings/settings_section_registry.h"

#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QSaveFile>
#include <QLabel>
#include <QHeaderView>
#include <QSplitter>
#include <QTreeWidget>

#include <algorithm>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>

// --- Version ------------------------------------------------------------
// section_fingerprints.cpp 1.1.70

// --- Version history ----------------------------------------------------
// v1.1.70: Import fingerprints... opens in the person's folder of the program's files
// v1.1.69: Restore Defaults reads the program's fingerprints file; Import only adds; Import before Export; the
//          service type in the pane
// v1.1.68: No Restore predefined fingerprints...; Restore Defaults and Delete keep no built-in ones
// v1.1.66: A grid (Name, Ports, Protocol, Steps) with the info pane; the fingerprint window keeps its size and place; 520 by 560 at first and at least
// v1.1.64: Export and Import fingerprints; the three dots' menu inside the window
// v1.1.61: Initial release

namespace chrono_ip_scanner {

namespace {

// Ports sort by the first port number, Steps by their number; the rest as text.
class FingerprintItem : public QTreeWidgetItem
{
public:
    using QTreeWidgetItem::QTreeWidgetItem;

    bool operator<(const QTreeWidgetItem& other) const override
    {
        const int column = treeWidget() != nullptr ? treeWidget()->sortColumn() : 0;
        if (column == 1 || column == 3) {
            return firstNumber(text(column)) < firstNumber(other.text(column));
        }
        return QString::compare(text(column), other.text(column), Qt::CaseInsensitive) < 0;
    }

private:
    static int firstNumber(const QString& text)
    {
        int number = 0;
        for (const QChar each : text) {
            if (!each.isDigit()) {
                break;
            }
            number = number * 10 + each.digitValue();
        }
        return number;
    }
};

const SettingsSectionRegistrar<FingerprintsSection> registrar(settings_sections::fingerprints,
                                                              QT_TRANSLATE_NOOP("SettingsSections", "Fingerprints"),
                                                              350);

} // namespace

FingerprintsSection::FingerprintsSection(const SettingsContext& context)
    : m_draft(ScanSetupDraft::shared(context.settings))
    , m_tree(new QTreeWidget)
    , m_new(new QPushButton(tr("New...")))
    , m_edit(new QPushButton(tr("Edit...")))
    , m_remove(new QPushButton(tr("Delete")))
    , m_more(new RoundButton)
    , m_moreMenu(new QMenu(m_more))
{
    m_tree->setObjectName(QStringLiteral("fingerprints"));
    m_tree->setColumnCount(4);
    m_tree->setHeaderLabels({tr("Name"), tr("Ports"), tr("Protocol"), tr("Steps")});
    m_tree->setRootIsDecorated(false);
    m_tree->setSortingEnabled(true);
    m_tree->sortByColumn(0, Qt::AscendingOrder);
    m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionsMovable(false);
    // The columns keep their shares of the grid's width; a dragged edge sets new ones (as in Profiles, Services).
    m_tree->viewport()->installEventFilter(this);
    connect(m_tree->header(), &QHeaderView::sectionResized, this, [this] {
        if (m_sharing) {
            return;
        }
        const double room = std::max(m_tree->viewport()->width(), 1);
        for (int column = 0; column < 3; ++column) {
            m_shares[column] = m_tree->columnWidth(column) / room;
        }
        m_shares[3] = std::max(0.05, 1.0 - m_shares[0] - m_shares[1] - m_shares[2]);
        showShares();
    });
    // The pane right of the grid shows the chosen fingerprint as text; open the first time (the owner).
    m_pane = new InfoPane(this, m_tree, context.settings, QStringLiteral("fingerprints/details"), true);
    m_new->setObjectName(QStringLiteral("new"));
    m_edit->setObjectName(QStringLiteral("edit"));
    m_remove->setObjectName(QStringLiteral("delete"));
    // Import first, then Export (the owner).
    QAction* importing = m_moreMenu->addAction(tr("Import fingerprints..."), this, &FingerprintsSection::askImport);
    importing->setObjectName(QStringLiteral("import"));
    QAction* exporting = m_moreMenu->addAction(tr("Export fingerprints..."), this, &FingerprintsSection::askExport);
    exporting->setObjectName(QStringLiteral("export"));
    m_more->setMenu(m_moreMenu);
    // The menu moves itself as it appears, its right edge on the button's right edge, so it stays inside the window
    // (the owner; as in Profiles, Services).
    m_moreMenu->installEventFilter(this);
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setAutoRaise(true);
    m_more->setText(QString(QChar(0x22EE))); // ⋮
    m_more->setToolTip(tr("More"));
    QFont large = font();
    large.setPointSizeF(large.pointSizeF() * 1.6);
    large.setBold(true);
    m_more->setFont(large);
    m_more->setFixedSize(scaledSize(28), scaledSize(28));
    m_pane->button()->setIcon(toolbarIcon(QStringLiteral("about")));
    m_pane->button()->setFixedSize(scaledSize(28), scaledSize(28));
    auto* top = new QHBoxLayout;
    auto* about = new QLabel(tr("A fingerprint recognizes a program by a conversation with its port. Choose it as "
                                "a service's Service type in Profiles, Services."));
    about->setWordWrap(true);
    top->addWidget(about, 1);
    top->addWidget(m_pane->button(), 0, Qt::AlignTop);
    top->addWidget(m_more, 0, Qt::AlignTop);
    rows()->addLayout(top);
    rows()->addWidget(m_pane->splitter(), 1);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(m_new);
    buttons->addWidget(m_edit);
    buttons->addWidget(m_remove);
    buttons->addStretch(1);
    rows()->addLayout(buttons);
    fillHeight();
    connect(m_new, &QPushButton::clicked, this, &FingerprintsSection::askNew);
    connect(m_edit, &QPushButton::clicked, this, &FingerprintsSection::askEdit);
    connect(m_remove, &QPushButton::clicked, this, &FingerprintsSection::askDelete);
    connect(m_tree, &QTreeWidget::currentItemChanged, this, &FingerprintsSection::showButtons);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &FingerprintsSection::askEdit);
    connect(m_draft.get(), &ScanSetupDraft::servicesChanged, this, [this] {
        showList(chosenKey());
    });
    showList();
}

void FingerprintsSection::load()
{
    m_draft->load();
    showList();
}

void FingerprintsSection::apply()
{
    m_draft->save();
}

void FingerprintsSection::showDefaults()
{
    // The program's fingerprints file overwrites the fingerprints it holds; the person's others stay (B10.6).
    QString why;
    const std::optional<QList<Fingerprint>> read = defaultFingerprints(&why);
    if (!read) {
        QMessageBox::warning(this, tr("Restore Defaults"), tr("Nothing was restored. %1").arg(why));
        return;
    }
    ServiceList list = m_draft->services();
    overwriteFingerprints(list, *read);
    m_draft->setServices(list);
}

void FingerprintsSection::showList(const QString& chosenKey)
{
    m_tree->clear();
    for (const Fingerprint& fingerprint : m_draft->services().fingerprints) {
        QStringList ports;
        QStringList protocols;
        for (const PortLine& line : fingerprint.ports) {
            ports.append(line.ports);
            protocols.append(protocolText(line.protocol));
        }
        protocols.removeDuplicates();
        auto* item = new FingerprintItem(m_tree, QStringList{fingerprint.name, ports.join(QStringLiteral(", ")),
                                                  protocols.join(QStringLiteral(", ")),
                                                  QString::number(fingerprint.steps.size())});
        item->setData(0, Qt::UserRole, fingerprint.key);
        if (fingerprint.key == chosenKey) {
            m_tree->setCurrentItem(item);
        }
    }
    showButtons();
}

QString FingerprintsSection::chosenKey() const
{
    const QTreeWidgetItem* chosen = m_tree->currentItem();
    return chosen != nullptr ? chosen->data(0, Qt::UserRole).toString() : QString();
}

void FingerprintsSection::showButtons()
{
    const bool chosen = m_tree->currentItem() != nullptr;
    m_edit->setEnabled(chosen);
    m_remove->setEnabled(chosen);
    showDetails();
}

void FingerprintsSection::showDetails()
{
    // The chosen fingerprint as text that only shows: its name, its service type, its default ports and its
    // conversation.
    const Fingerprint* fingerprint = m_draft->services().fingerprint(chosenKey());
    if (fingerprint == nullptr) {
        m_pane->text()->setText(tr("Choose a fingerprint to see its conversation."));
        return;
    }
    QString text = QStringLiteral("<b>%1</b>").arg(fingerprint->name.toHtmlEscaped());
    text += QStringLiteral("<p style=\"margin-top:10px; margin-bottom:2px\"><b>%1</b></p>").arg(tr("Service type"));
    text += serviceType(fingerprint->type).name.toHtmlEscaped() + QStringLiteral("<br>");
    text += QStringLiteral("<p style=\"margin-top:10px; margin-bottom:2px\"><b>%1</b></p>").arg(tr("Default ports"));
    for (const PortLine& line : fingerprint->ports) {
        text += QStringLiteral("%1 %2<br>").arg(line.ports.toHtmlEscaped(), protocolText(line.protocol));
    }
    if (fingerprint->ports.isEmpty()) {
        text += tr("None") + QStringLiteral("<br>");
    }
    text += QStringLiteral("<p style=\"margin-top:10px; margin-bottom:2px\"><b>%1</b></p>").arg(tr("Conversation"));
    bool grouped = false;
    for (const FingerprintStep& step : fingerprint->steps) {
        const bool check = step.command == FingerprintStep::Command::Accept || step.command == FingerprintStep::Command::Reject;
        const bool group = step.command == FingerprintStep::Command::And || step.command == FingerprintStep::Command::Or;
        grouped = group || (grouped && (check || step.command == FingerprintStep::Command::Wait));
        const QString indent = grouped && check ? QStringLiteral("&nbsp;&nbsp;&nbsp;&nbsp;") : QString();
        text += indent + QStringLiteral("<tt>%1</tt> %2<br>").arg(commandWord(step.command), step.text.toHtmlEscaped());
    }
    const QStringList users = servicesUsing(m_draft->services(), fingerprint->key);
    text += QStringLiteral("<p style=\"margin-top:10px; margin-bottom:2px\"><b>%1</b></p>").arg(tr("Used by"));
    text += users.isEmpty() ? tr("No service") : users.join(QStringLiteral("<br>")).toHtmlEscaped().replace(QStringLiteral("&lt;br&gt;"), QStringLiteral("<br>"));
    m_pane->text()->setText(text);
}

void FingerprintsSection::showShares()
{
    const int room = m_tree->viewport()->width();
    if (room <= 0) {
        return;
    }
    m_sharing = true;
    int used = 0;
    for (int column = 0; column < 3; ++column) {
        const int width = qRound(m_shares[column] * room);
        m_tree->setColumnWidth(column, width);
        used += width;
    }
    m_tree->setColumnWidth(3, std::max(room - used, 0));
    m_sharing = false;
}

QStringList FingerprintsSection::namesBut(const QString& key) const
{
    QStringList names;
    for (const Fingerprint& fingerprint : m_draft->services().fingerprints) {
        if (fingerprint.key != key) {
            names.append(fingerprint.name);
        }
    }
    return names;
}

void FingerprintsSection::askNew()
{
    FingerprintWindow window({}, namesBut({}), this);
    // Its size and place as it was left; the first time 520 by 560, which is also its smallest size, the title bar
    // included (the owner, 2 December 2026).
    new WindowPlace(&window, m_draft->settings(), QStringLiteral("fingerprint-window/geometry"), QSize(520, 560),
                    QSize(520, 560));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    Fingerprint fingerprint = window.fingerprint();
    fingerprint.key = newServiceKey();
    ServiceList list = m_draft->services();
    list.fingerprints.append(fingerprint);
    m_draft->setServices(list);
    showList(fingerprint.key);
}

void FingerprintsSection::askEdit()
{
    const Fingerprint* fingerprint = m_draft->services().fingerprint(chosenKey());
    if (fingerprint == nullptr) {
        return;
    }
    FingerprintWindow window(*fingerprint, namesBut(fingerprint->key), this);
    // Its size and place as it was left; the first time 520 by 560, which is also its smallest size, the title bar
    // included (the owner, 2 December 2026).
    new WindowPlace(&window, m_draft->settings(), QStringLiteral("fingerprint-window/geometry"), QSize(520, 560),
                    QSize(520, 560));
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    const Fingerprint changed = window.fingerprint();
    ServiceList list = m_draft->services();
    for (Fingerprint& each : list.fingerprints) {
        if (each.key == changed.key) {
            each = changed;
        }
    }
    m_draft->setServices(list);
    showList(changed.key);
}

void FingerprintsSection::askDelete()
{
    const QTreeWidgetItem* chosen = m_tree->currentItem();
    if (chosen == nullptr) {
        return;
    }
    const QString key = chosenKey();
    ServiceList list = m_draft->services();
    // A fingerprint a service still uses stays: the service would no longer be found (B10.6).
    if (const QStringList users = servicesUsing(list, key); !users.isEmpty()) {
        QMessageBox::information(this, tr("Delete fingerprint"),
                                 tr("\"%1\" is the Service type of %2. Give those services another Service type "
                                    "first, in Profiles, Services.")
                                     .arg(chosen->text(0), users.join(QStringLiteral(", "))));
        return;
    }
    const auto answer = QMessageBox::question(this, tr("Delete fingerprint"), tr("Delete \"%1\"?").arg(chosen->text(0)),
                                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    list.fingerprints.removeIf([&key](const Fingerprint& each) { return each.key == key; });
    m_draft->setServices(list);
    showList();
}

bool FingerprintsSection::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_tree->viewport() && event->type() == QEvent::Resize) {
        showShares();
    }
    if (watched == m_moreMenu && event->type() == QEvent::Show) {
        const QPoint corner = m_more->mapToGlobal(QPoint(m_more->width(), 0));
        m_moreMenu->move(corner.x() - m_moreMenu->width(), m_moreMenu->y());
    }
    return SettingsSection::eventFilter(watched, event);
}

void FingerprintsSection::askExport()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Export fingerprints"), QDir::home().filePath(QStringLiteral("chrono-ip-scanner-fingerprints.json")),
        tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(fingerprintFile(m_draft->services().fingerprints)) < 0
        || !file.commit()) {
        QMessageBox::warning(this, tr("Export fingerprints"),
                             tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString()));
    }
}

void FingerprintsSection::askImport()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Import fingerprints"), importFolder(),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    QString why;
    std::optional<QList<Fingerprint>> read;
    if (!file.open(QIODevice::ReadOnly)) {
        why = tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    } else {
        read = readFingerprintFile(file.readAll(), &why);
    }
    if (!read) {
        QMessageBox::warning(this, tr("Import fingerprints"), tr("Nothing was imported. %1").arg(why));
        return;
    }
    // Only what is not there yet is added; nothing is overwritten (the owner, 2 December 2026).
    ServiceList list = m_draft->services();
    const int added = addFingerprints(list, *read);
    m_draft->setServices(list);
    QString text = added == 1 ? tr("1 fingerprint imported.") : tr("%1 fingerprints imported.").arg(added);
    // One whose conversation cannot be held (a hand-edited file) is left out, and said so.
    const auto broken = std::count_if(read->cbegin(), read->cend(), [](const Fingerprint& each) {
        return !each.problem().isEmpty();
    });
    if (const qsizetype there = read->size() - added - broken; there > 0) {
        text += QLatin1Char(' ') + (there == 1 ? tr("1 was already there and stays as it is.")
                                               : tr("%1 were already there and stay as they are.").arg(there));
    }
    if (broken > 0) {
        text += QLatin1Char(' ') + (broken == 1 ? tr("1 was left out: its conversation cannot be held.")
                                                : tr("%1 were left out: their conversation cannot be held.").arg(broken));
    }
    QMessageBox::information(this, tr("Import fingerprints"), text);
}

} // namespace chrono_ip_scanner
