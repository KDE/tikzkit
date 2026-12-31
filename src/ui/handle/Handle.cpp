/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013-2014 Dominik Haumann <dhaumann@kde.org>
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

#include "Handle.h"
#include "MouseEvent.h"

namespace tikz {
namespace ui {

// size of a handle in pixels
static constexpr QRectF s_rect(-4, -4, 8, 8);

Handle::Handle(Type type, Position position, qreal zValue)
    : TikzItem(zValue)
    , m_type(type)
    , m_position(position)
{
}

Handle::Position Handle::handlePos() const
{
    return m_position;
}

Handle::Type Handle::handleType() const
{
    return m_type;
}

bool Handle::hasFixedSize() const
{
    return true;
}

bool Handle::contains(const QPointF & point) const
{
    // include the line
    return s_rect.adjusted(-0.5, -0.5, 0.5, 0.5).contains(point);
}

void Handle::mousePressEvent(MouseEvent * event)
{
    Q_EMIT mousePressed(this, event->scenePos, event->view);
}

void Handle::mouseMoveEvent(MouseEvent * event)
{
    Q_EMIT positionChanged(this, event->scenePos, event->view);
}

void Handle::mouseReleaseEvent(MouseEvent * event)
{
    Q_EMIT mouseReleased(this, event->scenePos, event->view);
}

DrawShape Handle::rectangle(const QColor & color) const
{
    QPainterPath path;
    path.addRect(s_rect);
    return handleShape(path, color);
}

DrawShape Handle::circle(const QColor & color) const
{
    QPainterPath path;
    path.addEllipse(s_rect);
    return handleShape(path, color);
}

DrawShape Handle::handleShape(const QPainterPath & path, const QColor & color) const
{
    DrawShape shape;
    shape.path = path;
    shape.strokeColor = Qt::black;
    shape.fillColor = isHovered() ? QColor(Qt::yellow) : color;
    return shape;
}

}
}

// kate: indent-width 4; replace-tabs on;
