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

#include "DrawShape.h"

#include <tikz/core/Style.h>
#include <tikz/core/tikz.h>

#include <QPainter>

namespace tikz {
namespace ui {

bool DrawShape::operator==(const DrawShape & other) const
{
    return path == other.path
        && fillColor == other.fillColor
        && strokeColor == other.strokeColor
        && strokeWidth == other.strokeWidth
        && cosmetic == other.cosmetic
        && capStyle == other.capStyle
        && joinStyle == other.joinStyle
        && dashPattern == other.dashPattern
        && opacity == other.opacity;
}

/**
 * This functions returns a dash pattern for the respective pen style.
 * The generated dash pattern follows the dash patterns defined by PGF/TikZ,
 * see file generic/pgf/frontendlayer/tikz/tikz.code.tex fur further details.
 *
 * The dots are as long as @p lineWidth. For double lines, this is the width of one
 * of the two lines, whereas @p penWidth is the total width that is drawn.
 *
 * If @p style has a tikz::PenStyle::SolidLine as pen style, an empty vector is returned.
 */
static QVector<qreal> dashPattern(qreal lineWidth, qreal penWidth, tikz::PenStyle style)
{
    //
    // NOTE: all calculations have the unit 'pt'
    //
    QVector<qreal> pattern;
    switch (style) {
        case tikz::PenStyle::SolidLine: break; // leave empty
        case tikz::PenStyle::DottedLine: pattern << lineWidth << 2; break;
        case tikz::PenStyle::DenselyDottedLine: pattern << lineWidth << 1; break;
        case tikz::PenStyle::LooselyDottedLine: pattern << lineWidth << 4; break;
        case tikz::PenStyle::DashedLine: pattern << 3 << 3; break;
        case tikz::PenStyle::DenselyDashedLine: pattern << 3 << 2; break;
        case tikz::PenStyle::LooselyDashedLine: pattern << 3 << 6; break;
        case tikz::PenStyle::DashDottedLine: pattern << 3 << 2 << lineWidth << 2; break;
        case tikz::PenStyle::DenselyDashDottedLine: pattern << 3 << 1 << lineWidth << 1; break;
        case tikz::PenStyle::LooselyDashDottedLine: pattern << 3 << 4 << lineWidth << 4; break;
        case tikz::PenStyle::DashDotDottedLine: pattern << 3 << 2 << lineWidth << 2 << lineWidth << 2; break;
        case tikz::PenStyle::DenselyDashDotDottedLine: pattern << 3 << 1 << lineWidth << 1 << lineWidth << 1; break;
        case tikz::PenStyle::LooselyDashDotDottedLine: pattern << 3 << 4 << lineWidth << 4 << lineWidth << 4; break;
        default: break;
    }

    // QPen::setDashPattern() expects multiples of the pen width
    for (int i = 0; i < pattern.size(); ++i) {
        pattern[i] /= penWidth;
    }
    return pattern;
}

QColor withoutAlpha(const QColor & color)
{
    return color.alpha() == 0 ? color : QColor(color.rgb());
}

DrawShapes filledPath(const QPainterPath & path, const tikz::core::Style * style)
{
    if (style->fillColor().alpha() == 0 || style->fillOpacity() == 0.0) {
        return {};
    }

    DrawShape shape;
    shape.path = path;
    shape.fillColor = style->fillColor();
    shape.opacity = style->fillOpacity();
    return {shape};
}

DrawShapes strokedPath(const QPainterPath & path, const tikz::core::Style * style)
{
    if (!style->penColor().isValid()) {
        return {};
    }

    const qreal penWidth = style->penWidth().toPoint();
    const auto pattern = dashPattern(style->lineWidth().toPoint(), penWidth, style->penStyle());

    DrawShape line;
    line.path = path;
    line.strokeColor = style->penColor();
    line.strokeWidth = penWidth;
    line.dashPattern = pattern;
    line.opacity = style->penOpacity();

    const qreal innerWidth = style->innerLineWidth().toPoint();
    if (!style->doubleLine() || innerWidth <= 0) {
        return {line};
    }

    // Draw the inner line on top, with dashes of the same length. As in TikZ, it has
    // the same opacity as the line.
    DrawShape innerLine = line;
    innerLine.strokeColor = withoutAlpha(style->innerLineColor());
    innerLine.opacity = style->totalPenOpacity();
    innerLine.strokeWidth = innerWidth;
    for (qreal & length : innerLine.dashPattern) {
        length *= penWidth / innerWidth;
    }
    return {line, innerLine};
}

void paintShapes(QPainter * painter, const DrawShapes & shapes)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    for (const DrawShape & shape : shapes) {
        QPen pen(Qt::NoPen);
        if (shape.strokeColor.alpha() > 0) {
            pen = QPen(shape.strokeColor, shape.strokeWidth, Qt::SolidLine, shape.capStyle, shape.joinStyle);
            pen.setMiterLimit(DrawShape::miterLimit);
            pen.setCosmetic(shape.cosmetic);
            if (!shape.dashPattern.isEmpty()) {
                pen.setDashPattern(shape.dashPattern);
            }
        }
        painter->setPen(pen);
        painter->setBrush(shape.fillColor.alpha() > 0 ? QBrush(shape.fillColor) : QBrush(Qt::NoBrush));
        painter->setOpacity(shape.opacity);
        painter->drawPath(shape.path);
    }
    painter->restore();
}

}
}

// kate: indent-width 4; replace-tabs on;
