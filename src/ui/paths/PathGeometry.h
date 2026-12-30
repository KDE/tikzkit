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

#ifndef TIKZ_UI_PATH_GEOMETRY_H
#define TIKZ_UI_PATH_GEOMETRY_H

#include "tikzui_export.h"

#include <tikz/core/PathSegment.h>

#include <QPainterPath>
#include <QPointF>

#include <functional>
#include <vector>

namespace tikz {
namespace core {
class Node;
}

namespace ui {

/**
 * Computes the course of a path exactly as TikZ does.
 *
 * This class only depends on the PathData and the borders of the nodes. It does
 * not know the graphics scene, so that all kinds of views can use it. All
 * positions are scene coordinates in pt.
 *
 * The rules are the ones of tikz.code.tex, tikzlibrarytopaths.code.tex and
 * pgfcorepathusage.code.tex:
 * - A node without anchor interrupts the path: the path stops at the border of
 *   the node, and continues with a new part at another point of the border.
 *   The exception are bended curves: the path continues where the curve ends.
 * - Arrows and shortening only affect the start and the end of the last part.
 *   Closed paths have neither of them.
 */
class TIKZKITUI_EXPORT PathGeometry
{
public:
    /**
     * Function that returns the point on the border of a node in the direction
     * @p rad, seen from the center of the node in scene coordinates.
     */
    using BorderFunction = std::function<QPointF(const tikz::core::Node * node, qreal rad)>;

    /**
     * Shape of a single segment, before shortening the path.
     */
    struct Segment
    {
        /// position of the start point. Center of the node, if there is no anchor.
        QPointF origin;
        /// first drawn point
        QPointF start;
        /// control points. For lines, these are the points at 1/3 and 2/3.
        QPointF control1;
        QPointF control2;
        /// last drawn point
        QPointF end;
        /// position of the end point. Center of the node, if there is no anchor.
        QPointF target;
        /// all drawn lines
        QPainterPath path;
    };

    /**
     * Position and rotation of an arrow tip.
     */
    struct ArrowTip
    {
        QPointF pos;
        qreal angle = 0.0; ///< in degree
    };

public:
    /**
     * Constructor: an empty path.
     */
    PathGeometry() = default;

    /**
     * Constructor: compute the course of @p data.
     */
    PathGeometry(const tikz::core::PathData & data, const BorderFunction & border);

    /**
     * Shorten the start and the end by the given distances in pt, and compute
     * the position of the arrow tips. Must be called at most once.
     */
    void shorten(qreal startDistance, qreal endDistance);

    /**
     * Returns the entire path.
     */
    QPainterPath path() const;

    /**
     * Returns true, if arrow tips are drawn.
     */
    bool hasArrowTips() const;

    /**
     * Returns the arrow tip at the start.
     */
    ArrowTip arrowTail() const;

    /**
     * Returns the arrow tip at the end.
     */
    ArrowTip arrowHead() const;

    /**
     * Returns the shapes of all segments. For closed paths, this contains one
     * more segment than the PathData: the line back to the start.
     */
    const std::vector<Segment> & segments() const;

    /**
     * Returns the position of the point @p index as in PathData::point(). For
     * nodes without anchor, this is the point on the border.
     */
    QPointF pointPos(int index) const;

    /**
     * Returns the index of the segment closest to @p pos, or -1 if there is none.
     */
    int segmentAt(const QPointF & pos) const;

    /**
     * Distance between a point and its control point of curves with @p looseness,
     * where @p start and @p end are the points connected by the curve.
     */
    static qreal controlDistance(const QPointF & start, const QPointF & end, qreal looseness);

private:
    struct Element
    {
        enum Type { MoveTo, LineTo, CurveTo, Close };
        Type type;
        QPointF pos;
        QPointF control1;
        QPointF control2;
    };
    friend class PathBuilder;

    QPointF m_startPos;
    std::vector<Element> m_elements;
    std::vector<Segment> m_segments;
    ArrowTip m_tail;
    ArrowTip m_head;
    bool m_hasArrowTips = false;
};

}
}

#endif // TIKZ_UI_PATH_GEOMETRY_H

// kate: indent-width 4; replace-tabs on;
