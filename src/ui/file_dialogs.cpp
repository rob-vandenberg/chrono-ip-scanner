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

#include "file_dialogs.h"

#include "toolbar_icon.h"

#include <QAbstractFileIconProvider>
#include <QFileDialog>
#include <QFileInfo>

// --- Version ------------------------------------------------------------
// file_dialogs.cpp 1.5.131

// --- Version history ----------------------------------------------------
// v1.5.131: Initial release: every file dialog is Qt's own, in the program's colours and icons (changelist CO)

namespace chrono_ip_scanner {

namespace {

// The program's own folder, file and drive icons in the theme in use, never the desktop's icon theme.
class ProgramFileIcons : public QAbstractFileIconProvider
{
public:
    QIcon icon(IconType type) const override
    {
        switch (type) {
        case Computer:
        case Drive:
        case Network:
            return toolbarIcon(QStringLiteral("drive"));
        case Desktop:
        case Folder:
        case Trashcan:
            return toolbarIcon(QStringLiteral("folder"));
        case File:
            break;
        }
        return toolbarIcon(QStringLiteral("file"));
    }

    QIcon icon(const QFileInfo& info) const override
    {
        if (info.isRoot()) {
            return icon(Drive);
        }
        return info.isDir() ? icon(Folder) : icon(File);
    }
};

QString chosen(QFileDialog& dialog)
{
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        return {};
    }
    return dialog.selectedFiles().constFirst();
}

void startAt(QFileDialog& dialog, const QString& path)
{
    const QFileInfo info(path);
    if (path.isEmpty() || info.isDir()) {
        dialog.setDirectory(path);
        return;
    }
    dialog.setDirectory(info.absolutePath());
    dialog.selectFile(info.fileName());
}

} // namespace

void useOwnFileDialog(QFileDialog& dialog)
{
    static ProgramFileIcons icons;
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setIconProvider(&icons);
}

QString chooseFileToOpen(QWidget* parent, const QString& caption, const QString& folder, const QString& filter)
{
    QFileDialog dialog(parent, caption, QString(), filter);
    useOwnFileDialog(dialog);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setFileMode(QFileDialog::ExistingFile);
    startAt(dialog, folder);
    return chosen(dialog);
}

QString chooseFileToSave(QWidget* parent, const QString& caption, const QString& proposed, const QString& filter)
{
    QFileDialog dialog(parent, caption, QString(), filter);
    useOwnFileDialog(dialog);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    startAt(dialog, proposed);
    return chosen(dialog);
}

} // namespace chrono_ip_scanner
