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

#include "settings/service_drag.h"

#include <QMimeData>
#include <QPainter>
#include <QTreeWidget>

// --- Version ------------------------------------------------------------
// service_drag.cpp 1.0.49

// --- Version history ----------------------------------------------------
// v1.0.49: Initial release

namespace chrono_ip_scanner::service_drag {

namespace {

const QString mimeType = QStringLiteral("application/x-chrono-ip-scanner-services");
constexpr qreal opacity = 0.3;
constexpr int mostRows = 8; // a long selection is drawn as its first rows

} // namespace

QMimeData* mimeData(const QStringList& keys)
{
    auto* data = new QMimeData;
    data->setData(mimeType, keys.join(QLatin1Char('\n')).toUtf8());
    return data;
}

QStringList keys(const QMimeData* data)
{
    if (data == nullptr || !data->hasFormat(mimeType)) {
        return {};
    }
    return QString::fromUtf8(data->data(mimeType)).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

QPixmap picture(QTreeWidget* tree, const QList<QTreeWidgetItem*>& rows)
{
    // The rows under each other, each as wide as the list shows it.
    QList<QPixmap> drawn;
    int width = 0;
    int height = 0;
    for (QTreeWidgetItem* row : rows) {
        // Only rows in sight can be drawn; those scrolled away are left out.
        const QRect place = tree->visualItemRect(row);
        if (place.isEmpty() || !tree->viewport()->rect().intersects(place) || drawn.size() == mostRows) {
            continue;
        }
        const QRect whole(0, place.top(), tree->viewport()->width(), place.height());
        drawn.append(tree->viewport()->grab(whole));
        width = std::max(width, whole.width());
        height += whole.height();
    }
    const qreal ratio = drawn.isEmpty() ? 1.0 : drawn.first().devicePixelRatio();
    QPixmap result(QSize(width, height) * ratio);
    result.setDevicePixelRatio(ratio);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setOpacity(opacity);
    int top = 0;
    for (const QPixmap& each : drawn) {
        painter.drawPixmap(0, top, each);
        top += qRound(each.height() / each.devicePixelRatio());
    }
    return result;
}

} // namespace chrono_ip_scanner::service_drag
