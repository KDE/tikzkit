/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2026 Dominik Haumann <dhaumann@kde.org>
 *
 * This library is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Library General Public License as published
 * by the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, see
 * <http://www.gnu.org/licenses/>.
 */

#include "PathHandle.h"

#include <QPainter>

namespace tikz {
namespace ui {

PathHandle::PathHandle(Role role, int index)
    : Handle(Handle::MoveHandle, Handle::UserPos)
    , m_role(role)
    , m_index(index)
{
    // points of the path are more important than control points
    setZValue(role == Point ? 11.0 : 10.0);
}

PathHandle::~PathHandle()
{
}

PathHandle::Role PathHandle::role() const
{
    return m_role;
}

int PathHandle::index() const
{
    return m_index;
}

void PathHandle::setCurrent(bool current)
{
    if (m_current != current) {
        m_current = current;
        update();
    }
}

void PathHandle::paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget)
{
    Q_UNUSED(widget);
    Q_UNUSED(option);

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);

    painter->setPen(Qt::black);
    painter->setBrush(isHovered() ? Qt::yellow : m_current ? QColor(255, 128, 0) : Qt::green);
    if (m_role == Point) {
        painter->drawRect(rect());
    } else {
        painter->drawEllipse(rect());
    }

    painter->restore();
}

}
}

// kate: indent-width 4; replace-tabs on;
