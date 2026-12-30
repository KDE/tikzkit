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

#ifndef TIKZ_PATH_SEGMENT_H
#define TIKZ_PATH_SEGMENT_H

#include "tikz.h"
#include "MetaPos.h"

#include <QJsonObject>

#include <variant>
#include <vector>

namespace tikz {
namespace core {

//
// Segments of a path. A segment starts at the end of the previous segment, or at
// PathData::start for the first one. Each type only has the members it needs.
//

/**
 * Straight line: -- (end)
 */
struct LineSegment
{
    MetaPos end;
};

/**
 * First horizontal, then vertical line: -| (end)
 */
struct HVLineSegment
{
    MetaPos end;
};

/**
 * First vertical, then horizontal line: |- (end)
 */
struct VHLineSegment
{
    MetaPos end;
};

/**
 * Bended curve: to[bend left=angle, looseness=looseness] (end)
 */
struct BendSegment
{
    MetaPos end;
    qreal angle = 30.0; ///< in degree, negative values bend to the right
    qreal looseness = 1.0;
};

/**
 * Curve with given directions: to[out=out, in=in, looseness=looseness] (end)
 */
struct InOutSegment
{
    MetaPos end;
    qreal out = 45.0; ///< in degree, direction in which the curve leaves the start
    qreal in = 135.0; ///< in degree, direction from which the curve reaches the end
    qreal looseness = 1.0;
};

/**
 * Bézier curve: .. controls +(control1) and +(control2) .. (end)
 */
struct BezierSegment
{
    tikz::Pos control1; ///< relative to the start of the segment
    tikz::Pos control2; ///< relative to the end of the segment
    MetaPos end;
};

/**
 * One segment of a path.
 *
 * Use std::visit() with Overloaded and one function per type to handle a
 * segment. This way, the compiler complains if a type is missing. The order is
 * the same as in tikz::SegmentType.
 */
using PathSegment = std::variant<LineSegment, HVLineSegment, VHLineSegment,
                                 BendSegment, InOutSegment, BezierSegment>;

/**
 * Combines several lambdas to one visitor for std::visit().
 */
template <class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

/**
 * Returns the type of @p segment.
 */
TIKZKITCORE_EXPORT tikz::SegmentType segmentType(const PathSegment & segment);

/**
 * Returns a segment of type @p type with default values that ends at @p end.
 */
TIKZKITCORE_EXPORT PathSegment createSegment(tikz::SegmentType type, const MetaPos & end);

/**
 * Returns the end position of @p segment.
 */
TIKZKITCORE_EXPORT const MetaPos & segmentEnd(const PathSegment & segment);

/**
 * Set the end position of @p segment to @p end.
 */
TIKZKITCORE_EXPORT void setSegmentEnd(PathSegment & segment, const MetaPos & end);

/**
 * The PathData describes the course of a path: the start position, followed by
 * any number of segments.
 *
 * PathData has value semantics. To change a path, take a copy of Path::data(),
 * modify it, and pass it to Path::setData().
 */
struct TIKZKITCORE_EXPORT PathData
{
    /**
     * Constructor: an empty path that starts at (0, 0) in @p document.
     */
    explicit PathData(Document * document);

    /**
     * Returns the number of points: the start, and the end of each segment.
     */
    int pointCount() const;

    /**
     * Returns the point @p index: 0 is the start, and i the end of segment i - 1.
     */
    const MetaPos & point(int index) const;

    /**
     * Set the point @p index to @p pos.
     */
    void setPoint(int index, const MetaPos & pos);

    /**
     * Load the data from the @p json object.
     * This also supports paths of old files, which only have a start and an end.
     */
    void load(const QJsonObject & json);

    /**
     * Save the data to a json object.
     */
    QJsonObject save() const;

    MetaPos start;
    std::vector<PathSegment> segments;

    /**
     * If true, a straight line connects the end with the start: -- cycle.
     * @note As in TikZ, nodes without anchor interrupt the path. In this case,
     *       only the part of the path since the last interruption is closed.
     */
    bool closed = false;
};

TIKZKITCORE_EXPORT bool operator==(const LineSegment & lhs, const LineSegment & rhs);
TIKZKITCORE_EXPORT bool operator==(const HVLineSegment & lhs, const HVLineSegment & rhs);
TIKZKITCORE_EXPORT bool operator==(const VHLineSegment & lhs, const VHLineSegment & rhs);
TIKZKITCORE_EXPORT bool operator==(const BendSegment & lhs, const BendSegment & rhs);
TIKZKITCORE_EXPORT bool operator==(const InOutSegment & lhs, const InOutSegment & rhs);
TIKZKITCORE_EXPORT bool operator==(const BezierSegment & lhs, const BezierSegment & rhs);
TIKZKITCORE_EXPORT bool operator==(const PathData & lhs, const PathData & rhs);

inline bool operator!=(const PathData & lhs, const PathData & rhs)
{
    return !(lhs == rhs);
}

}
}

#endif // TIKZ_PATH_SEGMENT_H

// kate: indent-width 4; replace-tabs on;
