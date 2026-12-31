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

#include "Ruler.h"

#include <tikz/core/Value.h>

#include <QFont>
#include <QPainter>

#include <cmath>

namespace tikz {
namespace ui {

Ruler::Ruler(QQuickItem * parent)
    : QQuickPaintedItem(parent)
{
}

void Ruler::setOrigin(qreal origin)
{
    if (m_origin != origin) {
        m_origin = origin;
        update();
    }
}

void Ruler::setUnit(tikz::Unit unit)
{
    if (m_unit != unit) {
        m_unit = unit;
        update();
    }
}

void Ruler::setPixelsPerPoint(qreal pixelsPerPoint)
{
    if (m_pixelsPerPoint != pixelsPerPoint) {
        m_pixelsPerPoint = pixelsPerPoint;
        update();
    }
}

void Ruler::setMousePos(qreal mousePos)
{
    if (m_mousePos != mousePos) {
        m_mousePos = mousePos;
        update();
    }
}

void Ruler::paint(QPainter * painter)
{
    painter->setRenderHints(QPainter::TextAntialiasing | QPainter::Antialiasing);
    painter->setPen(Qt::black);

    QFont font("Sans Serif Mono", 7);
    font.setStyleHint(QFont::TypeWriter, QFont::PreferOutline);
    painter->setFont(font);

    const bool isHorizontal = m_orientation == Qt::Horizontal;
    const qreal length = isHorizontal ? width() : height();
    const qreal pixelsPerUnit = m_pixelsPerPoint * tikz::Value(1, m_unit).toPoint();

    painter->save();
    painter->translate(isHorizontal ? m_origin : 0, isHorizontal ? 0 : m_origin);
    for (int i = std::floor(-m_origin / pixelsPerUnit); i < (length - m_origin) / pixelsPerUnit; ++i) {
        const qreal pos = i * pixelsPerUnit;
        if (isHorizontal) {
            painter->drawLine(QPointF(pos, 3), QPointF(pos, height()));
            painter->drawText(QPointF(pos + 1, 10), QString::number(i));
        } else {
            painter->drawLine(QPointF(3, pos), QPointF(width(), pos));
            painter->drawText(QPointF(4, pos - 2), QString::number(-i));
        }
    }
    painter->restore();

    drawMouseTick(painter);
}

void Ruler::drawMouseTick(QPainter * painter)
{
    // the tip of the triangle is at the edge to the drawing
    QPolygonF triangle;
    if (m_orientation == Qt::Horizontal) {
        const qreal bottom = height() - 1;
        triangle << QPointF(m_mousePos, bottom) << QPointF(m_mousePos + 4, bottom - 4) << QPointF(m_mousePos - 4, bottom - 4);
    } else {
        const qreal right = width() - 1;
        triangle << QPointF(right, m_mousePos) << QPointF(right - 4, m_mousePos - 4) << QPointF(right - 4, m_mousePos + 4);
    }
    painter->setPen(Qt::NoPen);
    painter->setBrush(Qt::black);
    painter->drawPolygon(triangle);
}

}
}

// kate: indent-width 4; replace-tabs on;
