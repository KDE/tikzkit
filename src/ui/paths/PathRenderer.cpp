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

#include <tikz/core/Style.h>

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

DrawShapes PathRenderer::shapes() const
{
    if (!m_style) {
        return {};
    }

    const QPainterPath path = m_geometry.path();
    DrawShapes shapes = filledPath(path, m_style) + strokedPath(path, m_style);

    if (m_geometry.hasArrowTips()) {
        const auto addTip = [&shapes](const AbstractArrow & arrow, const PathGeometry::ArrowTip & tip) {
            const QTransform transform = tipTransform(tip);
            for (DrawShape shape : arrow.shapes()) {
                shape.path = transform.map(shape.path);
                shapes.append(shape);
            }
        };
        addTip(*m_arrowTail, m_geometry.arrowTail());
        addTip(*m_arrowHead, m_geometry.arrowHead());
    }
    return shapes;
}

}
}

// kate: indent-width 4; replace-tabs on;
