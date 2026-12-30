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

#include "PathGeometry.h"

#include <tikz/core/Node.h>
#include <tikz/core/Style.h>

#include <QLineF>
#include <QtMath>

#include <cmath>
#include <limits>

namespace tikz {
namespace ui {

using namespace tikz::core;

// Precision of TeX is 1/65536 pt. Points closer than this are the same for pgf.
static constexpr qreal s_epsilon = 1.0 / 65536;

static bool isSame(const QPointF & a, const QPointF & b)
{
    return std::abs(a.x() - b.x()) < s_epsilon && std::abs(a.y() - b.y()) < s_epsilon;
}

/**
 * Same as \pgfpointnormalised: a null vector points upwards.
 */
static QPointF normalized(const QPointF & vector)
{
    const qreal length = std::hypot(vector.x(), vector.y());
    return length < s_epsilon ? QPointF(0, 1) : vector / length;
}

static QPointF polar(qreal degree, qreal length)
{
    const qreal rad = qDegreesToRadians(degree);
    return length * QPointF(std::cos(rad), std::sin(rad));
}

/**
 * Rotate @p pos around @p center.
 */
static QPointF rotated(const QPointF & pos, const QPointF & center, qreal degree)
{
    const qreal rad = qDegreesToRadians(degree);
    const QPointF d = pos - center;
    return center + QPointF(std::cos(rad) * d.x() - std::sin(rad) * d.y(),
                            std::sin(rad) * d.x() + std::cos(rad) * d.y());
}

/**
 * Translates the segments to lines and curves in the same way as TikZ. The names
 * of the corresponding macros are given in the functions.
 */
class PathBuilder
{
public:
    PathBuilder(PathGeometry * geometry, const PathGeometry::BorderFunction & border)
        : m_geometry(geometry)
        , m_border(border)
    {
    }

    void moveTo(const MetaPos & pos) // \tikz@moveto
    {
        m_last = pos.pos();
        m_waiting = shapeNode(pos);
        if (!m_waiting) {
            addMove(m_last);
        }
    }

    void add(const PathSegment & segment)
    {
        beginSegment();
        std::visit([this](const auto & s) { addSegment(s); }, segment);
        endSegment(segmentEnd(segment).pos());
    }

    void close() // \tikz@close
    {
        beginSegment();
        if (m_waiting) {
            addMove(m_last);
            m_waiting = nullptr;
        }
        m_geometry->m_elements.push_back({PathGeometry::Element::Close, m_lastMove, {}, {}});
        m_last = m_lastMove;
        endSegment(m_lastMove);
    }

private:
    //
    // one function per type of segment
    //
    void addSegment(const LineSegment & s) // \tikz@@lineto
    {
        QPointF end = s.end.pos();
        const Node * node = shapeNode(s.end);
        if (node) {
            end = borderToward(node, m_last);
        }
        flushMoveToward(end);
        addLine(end);
        finish(s.end, node);
    }

    void addSegment(const HVLineSegment & s) // \tikz@@hv@lineto
    {
        QPointF corner(s.end.pos().x().toPoint(), m_last.y());
        if (m_waiting) {
            corner.setY(flushMoveToward(corner).y());
        }
        addCorner(corner, s.end);
    }

    void addSegment(const VHLineSegment & s) // \tikz@@vh@lineto
    {
        QPointF corner(m_last.x(), s.end.pos().y().toPoint());
        if (m_waiting) {
            corner.setX(flushMoveToward(corner).x());
        }
        addCorner(corner, s.end);
    }

    void addSegment(const BendSegment & s) // \tikz@to@compute@relative
    {
        const qreal out = s.angle;
        const qreal in = 180.0 - s.angle;
        const QPointF target = s.end.pos();

        QPointF start = m_last;
        if (m_waiting) {
            start = borderToward(m_waiting, rotated(target, m_last, out));
        }
        QPointF end = target;
        if (const Node * node = shapeNode(s.end)) {
            end = borderToward(node, rotated(m_last, target, 180.0 + in));
        }

        // the angles are relative to the line between the start and the end
        const QPointF direction = normalized(end - start);
        const qreal angle = qRadiansToDegrees(std::atan2(direction.y(), direction.x()));
        const qreal distance = PathGeometry::controlDistance(start, end, s.looseness);

        // Start and end are coordinates: therefore, the path is not interrupted
        // by the node at the end.
        if (m_waiting) {
            addMove(start);
            m_waiting = nullptr;
        }
        addCurve(start + polar(angle + out, distance), end + polar(angle + in, distance), end);
        m_last = end;
    }

    void addSegment(const InOutSegment & s) // \tikz@to@compute
    {
        const Node * node = shapeNode(s.end);
        const QPointF start = m_waiting ? angleAnchor(m_waiting, s.out) : m_last;
        const QPointF end = node ? angleAnchor(node, s.in) : QPointF(s.end.pos());
        const qreal distance = PathGeometry::controlDistance(start, end, s.looseness);
        addControls(start + polar(s.out, distance), end + polar(s.in, distance), s.end);
    }

    void addSegment(const BezierSegment & s) // \tikz@curveA, \tikz@curveB
    {
        addControls(m_last + QPointF(s.control1), QPointF(s.end.pos()) + QPointF(s.control2), s.end);
    }

    //
    // helper functions
    //
    void addCorner(const QPointF & corner, const MetaPos & endPos)
    {
        const Node * node = shapeNode(endPos);
        addLine(corner);
        addLine(node ? borderToward(node, corner) : QPointF(endPos.pos()));
        finish(endPos, node);
    }

    void addControls(const QPointF & control1, const QPointF & control2, const MetaPos & endPos) // \tikz@curveC
    {
        flushMoveToward(control1);
        const Node * node = shapeNode(endPos);
        addCurve(control1, control2, node ? borderToward(node, control2) : QPointF(endPos.pos()));
        finish(endPos, node);
    }

    void finish(const MetaPos & endPos, const Node * node)
    {
        m_last = endPos.pos();
        m_waiting = node;
    }

    /**
     * Returns the node, if the path has to stop at its border.
     */
    static const Node * shapeNode(const MetaPos & pos)
    {
        return pos.anchor().isEmpty() ? pos.node() : nullptr;
    }

    QPointF borderToward(const Node * node, const QPointF & pos) const // \pgfpointshapeborder
    {
        const QPointF center = node->pos();
        const QPointF d = pos - center;
        return isSame(pos, center) ? center : m_border(node, std::atan2(d.y(), d.x()));
    }

    /**
     * Returns the anchor (node.angle), which rotates with the node.
     */
    QPointF angleAnchor(const Node * node, qreal degree) const
    {
        return m_border(node, qDegreesToRadians(degree + node->style()->rotation()));
    }

    QPointF flushMoveToward(const QPointF & pos) // \tikz@flush@moveto@toward
    {
        if (m_waiting) {
            addMove(borderToward(m_waiting, pos));
            m_waiting = nullptr;
        }
        return m_lastMove;
    }

    void addMove(const QPointF & pos)
    {
        m_geometry->m_elements.push_back({PathGeometry::Element::MoveTo, pos, {}, {}});
        m_lastMove = pos;
    }

    void addLine(const QPointF & pos)
    {
        m_geometry->m_elements.push_back({PathGeometry::Element::LineTo, pos, {}, {}});
    }

    void addCurve(const QPointF & control1, const QPointF & control2, const QPointF & end)
    {
        m_geometry->m_elements.push_back({PathGeometry::Element::CurveTo, end, control1, control2});
    }

    void beginSegment()
    {
        m_segment = PathGeometry::Segment();
        m_segment.origin = m_last;
        m_firstElement = m_geometry->m_elements.size();
    }

    void endSegment(const QPointF & target)
    {
        const auto & elements = m_geometry->m_elements;
        size_t i = m_firstElement;
        if (elements[i].type != PathGeometry::Element::MoveTo) {
            // continue at the end of the previous segment
            --i;
        }

        m_segment.start = elements[i].pos;
        m_segment.end = elements.back().pos;
        m_segment.target = target;
        m_segment.control1 = m_segment.start + (m_segment.end - m_segment.start) / 3.0;
        m_segment.control2 = m_segment.end + (m_segment.start - m_segment.end) / 3.0;

        m_segment.path.moveTo(m_segment.start);
        for (++i; i < elements.size(); ++i) {
            if (elements[i].type == PathGeometry::Element::CurveTo) {
                m_segment.control1 = elements[i].control1;
                m_segment.control2 = elements[i].control2;
                m_segment.path.cubicTo(m_segment.control1, m_segment.control2, elements[i].pos);
            } else {
                m_segment.path.lineTo(elements[i].pos);
            }
        }
        m_geometry->m_segments.push_back(m_segment);
    }

private:
    PathGeometry * m_geometry;
    const PathGeometry::BorderFunction & m_border;

    // current position. Center of the node, if there is no anchor.
    QPointF m_last;
    // node at the current position, if the next part of the path starts at its border
    const Node * m_waiting = nullptr;
    // start of the current part of the path
    QPointF m_lastMove;

    PathGeometry::Segment m_segment;
    size_t m_firstElement = 0;
};

PathGeometry::PathGeometry(const PathData & data, const BorderFunction & border)
{
    m_startPos = data.start.pos();
    if (data.segments.empty()) {
        return;
    }

    PathBuilder builder(this, border);
    builder.moveTo(data.start);
    for (const auto & segment : data.segments) {
        builder.add(segment);
    }
    if (data.closed) {
        builder.close();
    }
}

void PathGeometry::shorten(qreal startDistance, qreal endDistance)
{
    if (m_elements.empty() || m_elements.back().type == Element::Close) {
        return;
    }
    m_hasArrowTips = true;

    // first the end: move it towards the previous point, see \pgf@prep@straightend
    Element & last = m_elements.back();
    QPointF ref = m_elements[m_elements.size() - 2].pos;
    if (last.type == Element::CurveTo) {
        ref = !isSame(last.pos, last.control2) ? last.control2
            : !isSame(last.pos, last.control1) ? last.control1 : ref;
    }
    const QPointF endDirection = normalized(ref - last.pos);
    last.pos += endDistance * endDirection;
    m_head = {last.pos, qRadiansToDegrees(std::atan2(-endDirection.y(), -endDirection.x()))};

    // then the start of the last part. For very short lines, the already moved end
    // may be located behind the start, which turns the arrow tail around.
    size_t i = m_elements.size() - 1;
    while (m_elements[i].type != Element::MoveTo) {
        --i;
    }
    Element & first = m_elements[i];
    Element & second = m_elements[i + 1];
    ref = second.pos;
    if (second.type == Element::CurveTo) {
        ref = !isSame(first.pos, second.control1) ? second.control1
            : !isSame(first.pos, second.control2) ? second.control2 : ref;
    }
    const QPointF startDirection = normalized(ref - first.pos);
    if (second.type == Element::CurveTo && startDistance != 0 && isSame(first.pos, second.control1)) {
        // pgf also uses the reference point as control point
        second.control1 = ref;
    }
    first.pos += startDistance * startDirection;
    m_tail = {first.pos, qRadiansToDegrees(std::atan2(-startDirection.y(), -startDirection.x()))};
}

QPainterPath PathGeometry::path() const
{
    QPainterPath path;
    // PDF fills overlapping areas by default, Qt does not
    path.setFillRule(Qt::WindingFill);

    for (size_t i = 0; i < m_elements.size(); ++i) {
        const Element & e = m_elements[i];
        switch (e.type) {
            case Element::MoveTo:
                // nothing is drawn, if a path is closed right after an interruption
                if (i + 1 < m_elements.size() && m_elements[i + 1].type == Element::Close) {
                    return path;
                }
                path.moveTo(e.pos);
                break;
            case Element::LineTo: path.lineTo(e.pos); break;
            case Element::CurveTo: path.cubicTo(e.control1, e.control2, e.pos); break;
            case Element::Close: path.closeSubpath(); break;
        }
    }
    return path;
}

bool PathGeometry::hasArrowTips() const
{
    return m_hasArrowTips;
}

PathGeometry::ArrowTip PathGeometry::arrowTail() const
{
    return m_tail;
}

PathGeometry::ArrowTip PathGeometry::arrowHead() const
{
    return m_head;
}

const std::vector<PathGeometry::Segment> & PathGeometry::segments() const
{
    return m_segments;
}

QPointF PathGeometry::pointPos(int index) const
{
    if (index == 0) {
        return m_segments.empty() ? m_startPos : m_segments.front().start;
    }
    return m_segments[index - 1].end;
}

int PathGeometry::segmentAt(const QPointF & pos) const
{
    int nearest = -1;
    qreal minimum = std::numeric_limits<qreal>::max();
    for (size_t i = 0; i < m_segments.size(); ++i) {
        const auto polygons = m_segments[i].path.toSubpathPolygons();
        for (const QPolygonF & polygon : polygons) {
            for (int k = 1; k < polygon.size(); ++k) {
                const QPointF d = polygon[k] - polygon[k - 1];
                const qreal lengthSquared = QPointF::dotProduct(d, d);
                const qreal t = lengthSquared == 0 ? 0
                    : qBound(0.0, QPointF::dotProduct(pos - polygon[k - 1], d) / lengthSquared, 1.0);
                const qreal distance = QLineF(pos, polygon[k - 1] + t * d).length();
                if (distance < minimum) {
                    minimum = distance;
                    nearest = static_cast<int>(i);
                }
            }
        }
    }
    return nearest;
}

qreal PathGeometry::controlDistance(const QPointF & start, const QPointF & end, qreal looseness)
{
    // See \tikz@to@compute@distance@main: the length is computed with integers,
    // and up to 0.8% too large or too small. Do the same to get the same curves.
    const qreal dx = std::abs(end.x() - start.x());
    const qreal dy = std::abs(end.y() - start.y());
    const qreal longSide = qMax(dx, dy);
    if (longSide < s_epsilon) {
        return 0.0;
    }
    const int divisor = static_cast<int>(longSide / std::hypot(dx, dy) * 65536) / 255;
    return looseness * 0.3915 * 256 * longSide / divisor;
}

}
}

// kate: indent-width 4; replace-tabs on;
