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

#ifndef TIKZ_UI_PATH_OPERATIONS_H
#define TIKZ_UI_PATH_OPERATIONS_H

#include "tikzui_export.h"
#include "PathGeometry.h"

#include <tikz/core/PathSegment.h>

namespace tikz {
namespace ui {

/**
 * Functions to edit a path. All of them take the current data of a path, and
 * return the changed data. Pass the result to Path::setData().
 *
 * The @p geometry has to belong to @p data. The index of a segment may also be
 * the one of the line that closes the path, see PathGeometry::segments(). Then,
 * a segment that ends at the start is inserted, if required.
 *
 * All functions only depend on their parameters, so that they are independent
 * of the scene and its tools.
 */
namespace PathOperations {

/**
 * Convert the segment @p index to @p type.
 * If possible, the course of the path does not change: lines become curves that
 * look like a line, and curves only change if the new type cannot draw the same.
 */
TIKZKITUI_EXPORT tikz::core::PathData convertSegment(const tikz::core::PathData & data,
                                                     const PathGeometry & geometry,
                                                     int index, tikz::SegmentType type);

/**
 * Insert a point into the segment @p index at the position closest to @p pos.
 * The course of the path does not change. The new point has the index @p index + 1.
 */
TIKZKITUI_EXPORT tikz::core::PathData insertPoint(const tikz::core::PathData & data,
                                                  const PathGeometry & geometry,
                                                  int index, const QPointF & pos);

/**
 * Remove the @p point, see PathData::point(). Its two segments are merged. If
 * they have different types, the new segment is a line.
 */
TIKZKITUI_EXPORT tikz::core::PathData removePoint(const tikz::core::PathData & data, int point);

/**
 * Bend the segment @p index such that the middle of the curve is close to @p pos.
 * The segment is converted to a BendSegment, or to a LineSegment if it is not
 * bended anymore. The angle is rounded to multiples of @p angleStep in degree.
 */
TIKZKITUI_EXPORT tikz::core::PathData bendSegment(const tikz::core::PathData & data,
                                                  const PathGeometry & geometry,
                                                  int index, const QPointF & pos, qreal angleStep);

/**
 * Move the first or second control point of the segment @p index to @p pos.
 * This only has an effect on InOutSegment and BezierSegment. The angles of an
 * InOutSegment are rounded to multiples of @p angleStep in degree.
 */
TIKZKITUI_EXPORT tikz::core::PathData moveControlPoint(const tikz::core::PathData & data,
                                                       const PathGeometry & geometry,
                                                       int index, bool first,
                                                       const QPointF & pos, qreal angleStep);

}
}
}

#endif // TIKZ_UI_PATH_OPERATIONS_H

// kate: indent-width 4; replace-tabs on;
