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

#include "PathRenderer.h"
#include "AbstractArrow.h"
#include "Painter.h"

#include <tikz/core/Style.h>

#include <QPainter>
#include <QPainterPathStroker>

namespace tikz {
namespace ui {

PathRenderer::PathRenderer()
{
}

PathRenderer::~PathRenderer()
{
}

void PathRenderer::update(const tikz::core::PathData & data, tikz::core::Style * style,
                          const PathGeometry::BorderFunction & border)
{
    m_style = style;
    m_arrowTail.reset(::createArrow(style->arrowTail(), style));
    m_arrowHead.reset(::createArrow(style->arrowHead(), style));

    m_geometry = PathGeometry(data, border);
    m_geometry.shorten(style->shortenStart().toPoint() + m_arrowTail->rightExtend(),
                       style->shortenEnd().toPoint() + m_arrowHead->rightExtend());
}

const PathGeometry & PathRenderer::geometry() const
{
    return m_geometry;
}

static QTransform tipTransform(const PathGeometry::ArrowTip & tip)
{
    QTransform transform;
    transform.translate(tip.pos.x(), tip.pos.y());
    transform.rotate(tip.angle);
    return transform;
}

QPainterPath PathRenderer::outline(const tikz::Value & margin) const
{
    if (!m_style) {
        return QPainterPath();
    }

    QPainterPathStroker pps;
    pps.setJoinStyle(Qt::SvgMiterJoin); // same as in Painter::pen()
    pps.setMiterLimit(10);
    pps.setCapStyle(Qt::FlatCap);
    pps.setWidth(m_style->penWidth().toPoint() + margin.toPoint());

    QPainterPath path = pps.createStroke(m_geometry.path());
    path.setFillRule(Qt::WindingFill);
    if (m_geometry.hasArrowTips()) {
        path.addPath(tipTransform(m_geometry.arrowHead()).map(m_arrowHead->contour(margin.toPoint())));
        path.addPath(tipTransform(m_geometry.arrowTail()).map(m_arrowTail->contour(margin.toPoint())));
    }
    return path;
}

bool PathRenderer::isFilled() const
{
    return m_style && m_style->fillColor().alpha() != 0;
}

void PathRenderer::paint(QPainter * painter) const
{
    if (!m_style) {
        return;
    }

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);

    // draw area and line
    Painter p(painter, m_style);
    const QPainterPath path = m_geometry.path();
    p.fillPath(path);
    p.drawPath(path);

    // draw arrows
    if (m_geometry.hasArrowTips()) {
        painter->setPen(p.pen());
        painter->save();
            painter->setTransform(tipTransform(m_geometry.arrowTail()), true);
            m_arrowTail->draw(painter);
        painter->restore();
        painter->save();
            painter->setTransform(tipTransform(m_geometry.arrowHead()), true);
            m_arrowHead->draw(painter);
        painter->restore();
    }

    painter->restore();
}

}
}

// kate: indent-width 4; replace-tabs on;
