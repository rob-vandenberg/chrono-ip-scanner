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

#include "details_pane.h"

#include "language_switch.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "toolbar_icon.h"

#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QSettings>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// details_pane.cpp 1.3.111

// --- Version history ----------------------------------------------------
// v1.3.111: Its labels follow a change of language; the device shown stays (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.90: Print and Save on the main window's tab bar; the columns resizable and remembered
// v1.0.32: Services with a name and a port; only the services the Tools open are links
// v0.0.9: Initial release

namespace chrono_ip_scanner {

namespace {

const QString serviceWidthKey = QStringLiteral("view/details-service-width");

QString statusName(DeviceStatus status)
{
    switch (status) {
    case DeviceStatus::Alive:
        return DetailsPane::tr("Alive");
    case DeviceStatus::Dead:
        return DetailsPane::tr("Dead");
    case DeviceStatus::Unknown:
        break;
    }
    return DetailsPane::tr("Unknown");
}

QList<std::pair<QString, QString>> fieldsOf(const Device& device)
{
    const QString netbios = device.netbiosGroup.isEmpty() || device.name.isEmpty()
                                ? device.netbiosGroup
                                : device.netbiosGroup + QLatin1Char('\\') + device.name.toUpper();
    return {{DetailsPane::tr("Status:"), statusName(device.status)},
            {DetailsPane::tr("Operating system:"), QString()},
            {DetailsPane::tr("IP:"), device.address.toString()},
            {DetailsPane::tr("MAC:"), device.mac},
            {DetailsPane::tr("Manufacturer:"), device.manufacturer},
            {DetailsPane::tr("NetBIOS:"), netbios},
            {DetailsPane::tr("User:"), device.user},
            {DetailsPane::tr("Type:"), QString()},
            {DetailsPane::tr("Date:"), device.date},
            {DetailsPane::tr("Comments:"), device.comment}};
}

} // namespace

DetailsPane::DetailsPane(QSettings& settings, QWidget* parent)
    : QWidget(parent)
    , m_settings(settings)
    , m_title(new QLabel)
    , m_fields(new QLabel)
    , m_services(new QTableWidget(0, 2))
{
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Base);
    QFont bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_fields->setTextFormat(Qt::RichText);
    m_fields->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_services->verticalHeader()->hide();
    // Both columns can be dragged (the owner, 3 December 2026); Details takes the rest of the width. A width the
    // person gives Service is kept, in lines of text so it scales.
    m_services->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_services->horizontalHeader()->setStretchLastSection(true);
    connect(m_services->horizontalHeader(), &QHeaderView::sectionResized, this, [this](int column, int, int width) {
        if (column == 0 && !m_fitting && width > 0) {
            m_settings.setValue(serviceWidthKey, double(width) / fontMetrics().height());
        }
    });
    m_services->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_services->setSelectionMode(QAbstractItemView::NoSelection);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_title);
    layout->addWidget(m_fields);
    layout->addWidget(m_services, 1);
    setScaledMargins(layout, QMargins(8, 4, 8, 8));
    // The device shown stays, its labels in the language in use, also after a change (Part A section 5.1).
    showTranslated(this, [this] {
        m_services->setHorizontalHeaderLabels({tr("Service"), tr("Details")});
        showDevice(std::optional<Device>(m_device));
    });
}

void DetailsPane::showDevice(const std::optional<Device>& device)
{
    m_device = device;
    m_services->setRowCount(0);
    if (!device) {
        m_title->clear();
        m_fields->clear();
        return;
    }
    m_title->setText(shownName(*device));
    QString rows = QStringLiteral("<table cellspacing=\"0\" cellpadding=\"1\">");
    for (const auto& [label, value] : fieldsOf(*device)) {
        rows += QStringLiteral("<tr><td><b>%1</b></td><td style=\"padding-left:16px\">%2</td></tr>")
                    .arg(label.toHtmlEscaped(), value.toHtmlEscaped());
    }
    m_fields->setText(rows + QStringLiteral("</table>"));

    const auto addRow = [this](const QString& link, const QString& details, const std::function<void()>& open) {
        const int row = m_services->rowCount();
        m_services->insertRow(row);
        // A service no tool opens is its name, not a link.
        auto* name = new QLabel(open ? QStringLiteral("<a href=\"#\">%1</a>").arg(link.toHtmlEscaped())
                                     : link.toHtmlEscaped());
        name->setTextFormat(Qt::RichText);
        if (open) {
            connect(name, &QLabel::linkActivated, this, open);
        }
        m_services->setCellWidget(row, 0, name);
        m_services->setItem(row, 1, new QTableWidgetItem(details));
    };
    for (const DeviceService& service : device->services) {
        const bool opens = service.kind != DeviceService::Kind::Other;
        addRow(serviceHeading(service), service.banner,
               opens ? std::function<void()>([this, service] { emit serviceOpened(*m_device, service); })
                     : std::function<void()>());
    }
    for (const DeviceShare& share : device->shares) {
        addRow(share.isPrinter ? tr("Printer") : tr("Shared folder"), share.name,
               [this, share] { emit shareOpened(*m_device, share.name); });
    }
    fitServiceColumn();
}

void DetailsPane::fitServiceColumn()
{
    // Measured once the names are in their cells: a row is measured when it is added, while its cell is still empty.
    m_fitting = true;
    const double lines = m_settings.value(serviceWidthKey, 0.0).toDouble();
    if (lines > 0) {
        m_services->setColumnWidth(0, qRound(lines * fontMetrics().height()));
    } else {
        m_services->resizeColumnToContents(0);
    }
    m_fitting = false;
}

QString DetailsPane::asText() const
{
    if (!m_device) {
        return {};
    }
    QString text = shownName(*m_device) + QLatin1Char('\n');
    for (const auto& [label, value] : fieldsOf(*m_device)) {
        text += label + QLatin1Char(' ') + value + QLatin1Char('\n');
    }
    for (const DeviceService& service : m_device->services) {
        text += serviceText(service) + QLatin1Char('\n');
    }
    for (const DeviceShare& share : m_device->shares) {
        //: %1 is the name of the printer or the shared folder
        text += (share.isPrinter ? tr("Printer: %1") : tr("Shared folder: %1")).arg(share.name) + QLatin1Char('\n');
    }
    return text;
}

} // namespace chrono_ip_scanner
