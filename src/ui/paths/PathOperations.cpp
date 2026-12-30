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

#include "PathOperations.h"

#include <QtMath>

#include <cmath>

namespace tikz {
namespace ui {
namespace PathOperations {

using namespace tikz::core;

// number of positions on a segment that are used to find the closest one
static constexpr int s_samples = 200;

/**
 * Round @p value to multiples of @p step, but at most to 4 digits.
 */
static qreal rounded(qreal value, qreal step)
{
    if (step > 0.0) {
        value = std::round(value / step) * step;
    }
    return std::round(value * 10000.0) / 10000.0;
}

/**
 * Returns the angle of @p vector in degree.
 */
static qreal angleOf(const QPointF & vector)
{
    return qRadiansToDegrees(std::atan2(vector.y(), vector.x()));
}

/**
 * Returns the same direction in the range (-180, 180].
 */
static qreal normalizedAngle(qreal degree)
{
    degree = std::fmod(degree, 360.0);
    return degree > 180.0 ? degree - 360.0
         : degree <= -180.0 ? degree + 360.0
         : degree;
}

static qreal length(const QPointF & vector)
{
    return std::hypot(vector.x(), vector.y());
}

/**
 * Returns @p pos in cm, without disturbing digits: 0.0001 cm are not visible.
 */
static tikz::Pos toPos(const QPointF & pos)
{
    const tikz::Pos cm = tikz::Pos(pos).convertTo(tikz::Unit::Centimeter);
    return tikz::Pos(rounded(cm.x().value(), 0.0001), rounded(cm.y().value(), 0.0001),
                     tikz::Unit::Centimeter);
}

static MetaPos toMetaPos(const QPointF & pos, Document * document)
{
    MetaPos metaPos(document);
    metaPos.setPos(toPos(pos));
    return metaPos;
}

/**
 * If @p index is the closing line, add a segment for it.
 */
static PathData withSegment(PathData data, int index)
{
    if (index == static_cast<int>(data.segments.size())) {
        Q_ASSERT(data.closed);
        data.segments.push_back(LineSegment{data.start});
    }
    return data;
}

static bool isLine(const PathSegment & segment)
{
    return std::visit(Overloaded{
        [](const LineSegment &) { return true; },
        [](const HVLineSegment &) { return true; },
        [](const VHLineSegment &) { return true; },
        [](const BendSegment &) { return false; },
        [](const InOutSegment &) { return false; },
        [](const BezierSegment &) { return false; }
    }, segment);
}

/**
 * Angles of the control points in degree, seen from the start and the end, and
 * the looseness of a curve.
 */
struct Curve
{
    qreal out;
    qreal in;
    qreal looseness;
};

static Curve toCurve(const PathSegment & segment, const PathGeometry::Segment & shape)
{
    const qreal direction = angleOf(shape.end - shape.start);
    if (isLine(segment)) {
        return {direction, direction + 180.0, 1.0};
    }

    const QPointF first = shape.control1 - shape.start;
    const QPointF second = shape.control2 - shape.end;
    const qreal distance = PathGeometry::controlDistance(shape.start, shape.end, 1.0);
    return {length(first) > 0.0 ? angleOf(first) : direction,
            length(second) > 0.0 ? angleOf(second) : direction + 180.0,
            distance > 0.0 ? (length(first) + length(second)) / (2.0 * distance) : 1.0};
}

PathData convertSegment(const PathData & pathData, const PathGeometry & geometry,
                        int index, tikz::SegmentType type)
{
    PathData data = withSegment(pathData, index);
    PathSegment & segment = data.segments[index];
    if (segmentType(segment) == type) {
        return pathData;
    }

    const auto & shape = geometry.segments()[index];
    const Curve curve = toCurve(segment, shape);
    const qreal direction = angleOf(shape.end - shape.start);

    segment = createSegment(type, segmentEnd(segment));
    std::visit(Overloaded{
        [](LineSegment &) {},
        [](HVLineSegment &) {},
        [](VHLineSegment &) {},
        [&](BendSegment & s) {
            // use the average, if the curve is not symmetric
            const qreal out = normalizedAngle(curve.out - direction);
            const qreal in = normalizedAngle(180.0 + direction - curve.in);
            s.angle = rounded((out + in) / 2.0, 0.01);
            s.looseness = rounded(curve.looseness, 0.001);
        },
        [&](InOutSegment & s) {
            s.out = rounded(normalizedAngle(curve.out), 0.01);
            s.in = rounded(normalizedAngle(curve.in), 0.01);
            s.looseness = rounded(curve.looseness, 0.001);
        },
        [&](BezierSegment & s) {
            s.control1 = toPos(shape.control1 - shape.origin);
            s.control2 = toPos(shape.control2 - shape.target);
        }
    }, segment);
    return data;
}

/**
 * Returns the t in the range [0, 1], for which position(t) is closest to @p pos.
 */
template <typename Function>
static qreal closestPosition(const Function & position, const QPointF & pos)
{
    qreal closest = 0.5;
    const auto search = [&](qreal from, qreal to) {
        for (int i = 0; i <= s_samples; ++i) {
            const qreal t = qBound(0.0, from + i * (to - from) / s_samples, 1.0);
            if (length(position(t) - pos) < length(position(closest) - pos)) {
                closest = t;
            }
        }
    };
    constexpr qreal step = 1.0 / s_samples;
    search(0.0, 1.0);
    search(closest - step, closest + step);
    return closest;
}

PathData insertPoint(const PathData & pathData, const PathGeometry & geometry,
                     int index, const QPointF & pos)
{
    PathData data = withSegment(pathData, index);
    PathSegment & second = data.segments[index];
    const auto & shape = geometry.segments()[index];

    PathSegment first = second;
    if (isLine(second)) {
        const auto linePos = [&shape](qreal t) { return shape.path.pointAtPercent(t); };
        const QPointF point = linePos(closestPosition(linePos, pos));
        setSegmentEnd(first, toMetaPos(point, data.start.document()));
    } else {
        // split the curve according to de Casteljau
        const qreal t = closestPosition([&shape](qreal t) {
            const qreal s = 1.0 - t;
            return s * s * s * shape.start + 3 * s * s * t * shape.control1
                 + 3 * s * t * t * shape.control2 + t * t * t * shape.end;
        }, pos);
        const auto mix = [t](const QPointF & a, const QPointF & b) { return a + t * (b - a); };
        const QPointF a = mix(shape.start, shape.control1);
        const QPointF b = mix(shape.control1, shape.control2);
        const QPointF c = mix(shape.control2, shape.end);
        const QPointF ab = mix(a, b);
        const QPointF bc = mix(b, c);
        const QPointF point = mix(ab, bc);

        first = BezierSegment{toPos(a - shape.origin), toPos(ab - point),
                              toMetaPos(point, data.start.document())};
        second = BezierSegment{toPos(bc - point), toPos(c - shape.target), segmentEnd(second)};
    }

    data.segments.insert(data.segments.begin() + index, first);
    return data;
}

PathData removePoint(const PathData & pathData, int point)
{
    PathData data = pathData;
    if (data.segments.empty()) {
        return data;
    }

    if (point == 0) {
        data.start = segmentEnd(data.segments.front());
        data.segments.erase(data.segments.begin());
    } else if (point == static_cast<int>(data.segments.size())) {
        data.segments.pop_back();
    } else {
        const PathSegment first = data.segments[point - 1];
        PathSegment & second = data.segments[point];
        const MetaPos end = segmentEnd(second);
        if (first.index() != second.index()) {
            second = LineSegment{end};
        } else if (const auto bezier = std::get_if<BezierSegment>(&first)) {
            std::get<BezierSegment>(second).control1 = bezier->control1;
        } else if (const auto inOut = std::get_if<InOutSegment>(&first)) {
            std::get<InOutSegment>(second).out = inOut->out;
        }
        data.segments.erase(data.segments.begin() + point - 1);
    }
    return data;
}

PathData bendSegment(const PathData & pathData, const PathGeometry & geometry,
                     int index, const QPointF & pos, qreal angleStep)
{
    PathData data = withSegment(pathData, index);
    PathSegment & segment = data.segments[index];
    const auto & shape = geometry.segments()[index];

    // height of pos above the line from the start to the end
    const QPointF line = shape.end - shape.start;
    if (length(line) == 0.0) {
        return pathData;
    }
    const QPointF normal = QPointF(-line.y(), line.x()) / length(line);
    const qreal height = QPointF::dotProduct(pos - (shape.start + shape.end) / 2.0, normal);

    // The middle of a Bézier curve is at 3/4 of the height of the control points.
    // Hence: height = 3/4 * distance * sin(angle)
    const auto bend = std::get_if<BendSegment>(&segment);
    BendSegment result{segmentEnd(segment)};
    result.looseness = bend && bend->looseness > 0.0 ? bend->looseness : 1.0;
    const qreal maximum = 0.75 * PathGeometry::controlDistance(shape.start, shape.end, result.looseness);
    if (std::abs(height) <= maximum) {
        result.angle = rounded(qRadiansToDegrees(std::asin(height / maximum)), angleStep);
    } else {
        // more than a bend angle of 90 degree is only possible with a larger looseness
        result.angle = height > 0.0 ? 90.0 : -90.0;
        result.looseness = rounded(result.looseness * std::abs(height) / maximum, 0.01);
    }

    if (result.angle == 0.0) {
        segment = LineSegment{result.end};
    } else {
        segment = result;
    }
    return data;
}

PathData moveControlPoint(const PathData & pathData, const PathGeometry & geometry,
                          int index, bool first, const QPointF & pos, qreal angleStep)
{
    if (index >= static_cast<int>(pathData.segments.size())) {
        return pathData;
    }

    PathData data = pathData;
    const auto & shape = geometry.segments()[index];
    PathSegment & segment = data.segments[index];
    if (auto bezier = std::get_if<BezierSegment>(&segment)) {
        if (first) {
            bezier->control1 = toPos(pos - shape.origin);
        } else {
            bezier->control2 = toPos(pos - shape.target);
        }
    } else if (auto inOut = std::get_if<InOutSegment>(&segment)) {
        const QPointF vector = pos - (first ? shape.start : shape.end);
        const qreal distance = PathGeometry::controlDistance(shape.start, shape.end, 1.0);
        if (length(vector) > 0.0 && distance > 0.0) {
            qreal & angle = first ? inOut->out : inOut->in;
            angle = normalizedAngle(rounded(rounded(angleOf(vector), angleStep), 0.01));
            inOut->looseness = rounded(length(vector) / distance, 0.05);
        }
    }
    return data;
}

}
}
}

// kate: indent-width 4; replace-tabs on;
