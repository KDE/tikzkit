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

#include "QuickShapes.h"

#include <QPainterPathStroker>
#include <QTransform>
#include <QVariantMap>

#include <cmath>

namespace tikz {
namespace ui {

// maximum deviation of a curve in pt
static constexpr qreal s_maxError = 0.01;

// QPainterPathStroker has a fixed precision, therefore create larger outlines
static constexpr qreal s_outlineScale = 16.0;

static QString toString(const QPointF & point)
{
    return QString::number(point.x(), 'g', 9) + ' ' + QString::number(point.y(), 'g', 9) + ' ';
}

/**
 * Add the Bézier curve from @p a to @p d with the control points @p b and @p c as
 * quadratic curves. Qt Quick also does this, but not as precise as required.
 */
static void addCurve(QString & path, const QPointF & a, const QPointF & b, const QPointF & c, const QPointF & d)
{
    const QPointF error = std::sqrt(3.0) / 36.0 * (d - 3 * c + 3 * b - a);
    if (std::hypot(error.x(), error.y()) <= s_maxError) {
        path += 'Q' + toString((3 * (b + c) - a - d) / 4) + toString(d);
        return;
    }

    // split the curve into two halves
    const QPointF ab = (a + b) / 2;
    const QPointF bc = (b + c) / 2;
    const QPointF cd = (c + d) / 2;
    const QPointF abc = (ab + bc) / 2;
    const QPointF bcd = (bc + cd) / 2;
    const QPointF middle = (abc + bcd) / 2;
    addCurve(path, a, ab, abc, middle);
    addCurve(path, middle, bcd, cd, d);
}

/**
 * Returns @p path in the SVG path syntax.
 */
static QString svgPath(const QPainterPath & path)
{
    QString svg;
    for (int i = 0; i < path.elementCount(); ++i) {
        const auto element = path.elementAt(i);
        if (element.isMoveTo()) {
            svg += 'M' + toString(element);
        } else if (element.isLineTo()) {
            svg += 'L' + toString(element);
        } else {
            addCurve(svg, path.elementAt(i - 1), element, path.elementAt(i + 1), path.elementAt(i + 2));
            i += 2;
        }
    }
    return svg;
}

/**
 * Returns the area covered by the line of @p shape.
 */
static QPainterPath outline(const DrawShape & shape)
{
    QPainterPathStroker stroker;
    stroker.setWidth(shape.strokeWidth * s_outlineScale);
    stroker.setCapStyle(shape.capStyle);
    stroker.setJoinStyle(shape.joinStyle);
    stroker.setMiterLimit(DrawShape::miterLimit);
    if (!shape.dashPattern.isEmpty()) {
        stroker.setDashPattern(shape.dashPattern);
    }

    const auto scale = QTransform::fromScale(s_outlineScale, s_outlineScale);
    QPainterPath path = scale.inverted().map(stroker.createStroke(scale.map(shape.path)));
    path.setFillRule(Qt::WindingFill);
    return path;
}

/**
 * Returns true, if @p path has a corner with less than 60 degree.
 *
 * Miters are longer than DrawShape::miterLimit below 11.5 degree. However, without
 * a graphics card, Qt Quick only draws up to one line width around the path. Miters
 * are longer than that below 60 degree, so their tips would be cut off.
 */
static bool hasSharpCorner(const QPainterPath & path)
{
    for (const QPolygonF & polygon : path.toSubpathPolygons()) {
        const int corners = polygon.isClosed() ? polygon.size() - 1 : polygon.size() - 2;
        for (int i = 1; i <= corners; ++i) {
            const QLineF in(polygon[i], polygon[i - 1]);
            const QLineF out(polygon[i], polygon[i + 1 < polygon.size() ? i + 1 : 1]);
            const qreal product = QPointF::dotProduct(in.p2() - in.p1(), out.p2() - out.p1());
            if (product > std::cos(M_PI / 3) * in.length() * out.length()) {
                return true;
            }
        }
    }
    return false;
}

/**
 * Returns true, if Qt Quick draws the line of @p shape wrong.
 */
static bool needsOutline(const DrawShape & shape)
{
    if (shape.cosmetic) {
        return false;
    }
    return shape.opacity * shape.strokeColor.alphaF() < 1.0
        || (shape.joinStyle == Qt::SvgMiterJoin && hasSharpCorner(shape.path));
}

static QColor withOpacity(QColor color, qreal opacity)
{
    color.setAlphaF(color.alphaF() * opacity);
    return color;
}

QVariantList quickShapes(const DrawShapes & shapes)
{
    QVariantList list;
    for (const DrawShape & shape : shapes) {
        if (shape.fillColor.alpha() > 0) {
            list.append(QVariantMap{
                {"path", svgPath(shape.path)},
                {"fillColor", withOpacity(shape.fillColor, shape.opacity)},
                {"windingFill", shape.path.fillRule() == Qt::WindingFill}
            });
        }
        if (shape.strokeColor.alpha() == 0) {
            continue;
        }

        const QColor color = withOpacity(shape.strokeColor, shape.opacity);
        if (needsOutline(shape)) {
            list.append(QVariantMap{
                {"path", svgPath(outline(shape))},
                {"fillColor", color},
                {"windingFill", true}
            });
        } else {
            // Qt Quick only supports Qt::MiterJoin, the difference is a long miter
            const auto joinStyle = shape.joinStyle == Qt::SvgMiterJoin ? Qt::MiterJoin : shape.joinStyle;
            list.append(QVariantMap{
                {"path", svgPath(shape.path)},
                {"strokeColor", color},
                {"strokeWidth", shape.strokeWidth},
                {"cosmetic", shape.cosmetic},
                {"capStyle", static_cast<int>(shape.capStyle)},
                {"joinStyle", static_cast<int>(joinStyle)},
                {"dashPattern", QVariant::fromValue(shape.dashPattern)}
            });
        }
    }
    return list;
}

}
}

// kate: indent-width 4; replace-tabs on;
