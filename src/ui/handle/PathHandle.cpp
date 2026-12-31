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

namespace tikz {
namespace ui {

PathHandle::PathHandle(Role role, int index)
    // points of the path are more important than control points
    : Handle(Handle::MoveHandle, Handle::UserPos, role == Point ? 11.0 : 10.0)
    , m_role(role)
    , m_index(index)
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
        updateShapes();
    }
}

DrawShapes PathHandle::createShapes() const
{
    const QColor color = m_current ? QColor(255, 128, 0) : QColor(Qt::green);
    return {m_role == Point ? rectangle(color) : circle(color)};
}

}
}

// kate: indent-width 4; replace-tabs on;
