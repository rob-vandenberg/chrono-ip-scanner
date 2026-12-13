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

#include "main_window.h"
#include "c_message_box.h"

#include "file_dialogs.h"

#include "details_pane.h"
#include "device_export.h"
#include "device_list_model.h"
#include "device_view.h"
#include "fixed_dialog.h"
#include "range_box.h"
#include "window_place.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QPrinter>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextDocument>

// --- Version ------------------------------------------------------------
// main_window_files.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: Print Preview keeps its size at 100% (WindowPlace) (changelist DF)
// v1.5.142: CMessageBox in place of QMessageBox, so the boxes scale (changelist CZ)
// v1.5.131: Every file dialog is Qt's own, with the program's icons (changelist CO)
// v1.3.110: The translator's note on the file filter, not on Open (changelist BV)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v0.0.22: The print preview centred on the main window the first time
// v0.0.11: Initial release: Save as, Scan from file, favorites kept and loaded, Print preview, Print

namespace chrono_ip_scanner {

namespace {

const QString favoritesKey = QStringLiteral("favorites/list");
const QString oldPreviewKey = QStringLiteral("print-preview/geometry");
const QString previewKey = QStringLiteral("print-preview/place");
// The largest ranges file read, so a wrong choice never reads a film into the range box.
constexpr qint64 largestRangesFile = 1024 * 1024;
// The columns' names as the export picks them (context DeviceExport), in the order of DeviceListModel::Column: the
// list's own names are translated in a context of their own, so a translation never makes a column go missing.
const char* const exportNames[DeviceListModel::ColumnCount] = {
    "Status", "Name", "IP", "NetBIOS group", "Manufacturer", "MAC address", "User", "Date", "Comments"};

QString documents()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

} // namespace

void MainWindow::makeFileActions()
{
    const MainActions& a = m_actions;
    connect(a.saveAs, &QAction::triggered, this, [this] { askSave(currentModel().devices()); });
    connect(a.saveSelected, &QAction::triggered, this, [this] { askSave(selectedDevices()); });
    connect(a.scanFromFile, &QAction::triggered, this, [this] {
        const QString path = chooseFileToOpen(this, tr("Open"), documents(),
                                                          //: Keep "(*.txt)" exactly: it chooses the files shown
                                                          tr("IP Scanner ranges (*.txt)"));
        if (!path.isEmpty() && readRanges(path)) {
            startScan();
        }
    });
    connect(a.loadFavorites, &QAction::triggered, this, [this] {
        const QString path = chooseFileToOpen(this, tr("Open"), documents(),
                                                          //: Keep "(*.xml)" exactly: it chooses the files shown
                                                          tr("Xml files (*.xml)"));
        if (!path.isEmpty() && !loadFavorites(path)) {
            CMessageBox::warning(this, windowTitle(), tr("%1 holds no favorites this program can read.").arg(path));
        }
    });
    connect(a.print, &QAction::triggered, this, [this] {
        QPrinter printer(QPrinter::HighResolution);
        QPrintDialog dialog(&printer, this);
        if (dialog.exec() == QDialog::Accepted) {
            QTextDocument document;
            document.setHtml(printedList());
            document.print(&printer);
        }
    });
    connect(a.printPreview, &QAction::triggered, this, [this] {
        QPrinter printer(QPrinter::HighResolution);
        // A window: it can be resized, and comes back at its size and place (Part A, section 3).
        QPrintPreviewDialog preview(&printer, this);
        //: %1 is the address ranges in the range box
        preview.setWindowTitle(tr("Print Preview: %1").arg(m_rangeBox->text()));
        preview.setWindowFlags(Qt::Window);
        // Its size at 100% and its place as it was left, so the size follows the UI scaling (application-requirements.md,
        // section 2.3); the first time centred on the main window.
        takeOverGeometry(&preview, m_settings, oldPreviewKey, previewKey);
        new WindowPlace(&preview, m_settings, previewKey);
        connect(&preview, &QPrintPreviewDialog::paintRequested, this, [this](QPrinter* target) {
            QTextDocument document;
            document.setHtml(printedList());
            document.print(target);
        });
        preview.exec();
    });
    for (DetailsPane* details : {m_resultsDetails, m_favoritesDetails}) {
        connect(details, &DetailsPane::saveRequested, this, [this, details] {
            if (details->device()) {
                askSave({*details->device()});
            }
        });
        connect(details, &DetailsPane::printRequested, this, [this, details] {
            QPrinter printer(QPrinter::HighResolution);
            QPrintDialog dialog(&printer, this);
            if (details->device() && dialog.exec() == QDialog::Accepted) {
                QTextDocument document;
                document.setHtml(toHtml({*details->device()}, exportColumns(shownColumns()), windowTitle()));
                document.print(&printer);
            }
        });
    }
    // The favorites are kept between starts (B6.9), in the settings file, so Delete stored data removes them.
    readKeptFavorites();
    for (const auto signal : {&QAbstractItemModel::rowsInserted, &QAbstractItemModel::rowsRemoved}) {
        connect(m_favoritesModel, signal, this, &MainWindow::keepFavorites);
    }
    connect(m_favoritesModel, &QAbstractItemModel::dataChanged, this, &MainWindow::keepFavorites);
    connect(m_favoritesModel, &QAbstractItemModel::modelReset, this, &MainWindow::keepFavorites);
}

QStringList MainWindow::shownColumns() const
{
    QStringList shown;
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        if (!currentView()->isColumnHidden(column)) {
            shown.append(QCoreApplication::translate("DeviceExport", exportNames[column]));
        }
    }
    return shown;
}

QString MainWindow::printedList() const
{
    return toHtml(currentModel().devices(), exportColumns(shownColumns()), m_rangeBox->text());
}

void MainWindow::askSave(const QList<Device>& devices)
{
    if (devices.isEmpty()) {
        return;
    }
    // Qt's own save window, which can carry the comma option of the reference program's (B8.1).
    QFileDialog dialog(this, tr("Save"), documents());
    useOwnFileDialog(dialog);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    // The chosen filter is read back by its "(*.ext)" part, which every translation keeps.
    //: Keep "(*.html)" exactly: the program reads it back
    const QString html = tr("HTML (*.html)");
    //: Keep "(*.xml)" exactly: the program reads it back
    const QString xml = tr("XML (*.xml)");
    //: Keep "(*.csv)" exactly: the program reads it back
    const QString csv = tr("CSV (*.csv)");
    dialog.setNameFilters({html, xml, csv});
    auto* comma = new QCheckBox(tr("Use comma as CSV delimiter"), &dialog);
    comma->setChecked(m_settings.value(QStringLiteral("save/comma"), false).toBool());
    if (auto* grid = qobject_cast<QGridLayout*>(dialog.layout())) {
        grid->addWidget(comma, grid->rowCount(), 0, 1, grid->columnCount());
    }
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        return;
    }
    QString path = dialog.selectedFiles().first();
    // The ending of the chosen kind, when the name has none of the three.
    const QString filter = dialog.selectedNameFilter();
    const QString ending = filter.contains(QLatin1String(".xml"))   ? QStringLiteral(".xml")
                           : filter.contains(QLatin1String(".csv")) ? QStringLiteral(".csv")
                                                                    : QStringLiteral(".html");
    if (!path.endsWith(QLatin1String(".html"), Qt::CaseInsensitive) && !path.endsWith(QLatin1String(".xml"), Qt::CaseInsensitive)
        && !path.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive)) {
        path += ending;
    }
    m_settings.setValue(QStringLiteral("save/comma"), comma->isChecked());
    if (!saveDevices(devices, path, comma->isChecked())) {
        CMessageBox::warning(this, windowTitle(), tr("%1 could not be written. Is the disk full, or the folder read-only?").arg(path));
    }
}

bool MainWindow::saveDevices(const QList<Device>& devices, const QString& path, bool comma)
{
    QByteArray content;
    if (path.endsWith(QLatin1String(".xml"), Qt::CaseInsensitive)) {
        content = toXml(devices);
    } else if (path.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive)) {
        content = toCsv(devices, exportColumns(shownColumns()), comma);
    } else {
        content = toHtml(devices, exportColumns(shownColumns()), m_rangeBox->text()).toUtf8();
    }
    // Written aside and put in place at once: a full disk never leaves half a file behind.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(content);
    return file.commit();
}

bool MainWindow::loadFavorites(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const std::optional<QList<Device>> devices = fromXml(file.readAll());
    if (!devices || devices->isEmpty()) {
        return false;
    }
    addToFavorites(*devices);
    m_tabs->setCurrentIndex(1);
    return true;
}

bool MainWindow::readRanges(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text) || file.size() > largestRangesFile) {
        CMessageBox::warning(this, windowTitle(), tr("%1 could not be read.").arg(path));
        return false;
    }
    // One range per line, or several on a line; lines starting with # are notes.
    QStringList ranges;
    for (const QByteArray& line : file.readAll().split('\n')) {
        const QString text = QString::fromUtf8(line).trimmed();
        if (!text.isEmpty() && !text.startsWith(QLatin1Char('#'))) {
            ranges.append(text);
        }
    }
    m_tabs->setCurrentIndex(0);
    m_rangeBox->setText(ranges.join(QStringLiteral(", ")));
    return !ranges.isEmpty();
}

void MainWindow::keepFavorites()
{
    m_settings.setValue(favoritesKey, QString::fromUtf8(toXml(m_favoritesModel->devices())));
}

void MainWindow::readKeptFavorites()
{
    const QByteArray kept = m_settings.value(favoritesKey).toString().toUtf8();
    if (kept.isEmpty()) {
        return;
    }
    // A damaged list is left out, never a reason not to start.
    if (const std::optional<QList<Device>> devices = fromXml(kept)) {
        // Read before the list is watched for changes, so reading it never writes it back.
        for (const Device& device : *devices) {
            m_favoritesModel->putDevice(device);
        }
    }
}

} // namespace chrono_ip_scanner
