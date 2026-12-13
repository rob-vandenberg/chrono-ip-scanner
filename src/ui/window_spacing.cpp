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

#include "window_spacing.h"

#include "settings/program_scale.h"

#include <QApplication>
#include <QBoxLayout>
#include <QDialogButtonBox>
#include <QEvent>
#include <QLayout>
#include <QMessageBox>
#include <QSpacerItem>

#include <algorithm>

// --- Version ------------------------------------------------------------
// window_spacing.cpp 1.5.151

// --- Version history ----------------------------------------------------
// v1.5.151: Qt's own boxes spaced again after Qt wraps their text (changelist DI)
// v1.1.66: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int edge = 12;          // pixels at 100%, on all four sides
constexpr int aboveButtons = 24; // pixels at 100%, above the row of buttons

class MessageBoxSpacing : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        // As it shows, and again when Qt has wrapped its text and given the box its size (in its own showEvent, after
        // this filter has seen the Show): the room above its buttons is measured from what is laid out then
        // (application-requirements.md, section 2.6; changelist DI).
        auto* box = qobject_cast<QMessageBox*>(watched);
        if (box != nullptr && box->layout() != nullptr && !m_spacing
            && (event->type() == QEvent::Show || (event->type() == QEvent::Resize && box->isVisible()))) {
            m_spacing = true;
            space(box);
            m_spacing = false;
        }
        return QObject::eventFilter(watched, event);
    }

private:
    static void space(QMessageBox* box)
    {
        QLayout* layout = box->layout();
        const int margin = scaledSize(edge);
        layout->setContentsMargins(margin, margin, margin, margin);
        auto* buttons = box->findChild<QDialogButtonBox*>();
        if (buttons == nullptr) {
            return;
        }
        // Qt lays the box out itself: the room between the lowest of its contents and the buttons is measured as it is
        // laid out now, and made 24 pixels.
        layout->activate();
        const int above = buttons->contentsMargins().top();
        int lowest = -1;
        for (QWidget* each : box->findChildren<QWidget*>(Qt::FindDirectChildrenOnly)) {
            if (each != buttons && each->isVisibleTo(box) && each->geometry().bottom() < buttons->geometry().top()) {
                lowest = std::max(lowest, each->geometry().bottom());
            }
        }
        if (lowest < 0) {
            return;
        }
        const int gap = buttons->geometry().top() + above - lowest - 1;
        const int wanted = std::max(0, above + scaledSize(aboveButtons) - gap);
        if (wanted == above) {
            return;
        }
        buttons->setContentsMargins(0, wanted, 0, 0);
        // Once Qt has fixed the box's size, the box grows or shrinks by the change itself.
        if (box->minimumHeight() == box->maximumHeight()) {
            box->setFixedHeight(box->height() + wanted - above);
        } else {
            layout->activate();
            box->adjustSize();
        }
    }

    bool m_spacing = false;
};

} // namespace

void applySpacingStandard(QBoxLayout* windowLayout)
{
    // Before the last item (the buttons): room that makes 24 together with the layout's own spacing, which Qt puts on
    // one side of a spacer only.
    auto* room = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
    windowLayout->insertSpacerItem(windowLayout->count() - 1, room);
    whenScaled(windowLayout, [windowLayout, room] {
        const int margin = scaledSize(edge);
        windowLayout->setContentsMargins(margin, margin, margin, margin);
        room->changeSize(0, std::max(0, scaledSize(aboveButtons) - std::max(windowLayout->spacing(), 0)),
                         QSizePolicy::Minimum, QSizePolicy::Fixed);
        windowLayout->invalidate();
    });
}

void spaceMessageBoxes()
{
    static auto* filter = new MessageBoxSpacing(qApp);
    qApp->installEventFilter(filter);
}

} // namespace chrono_ip_scanner
