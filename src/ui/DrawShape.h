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

#ifndef TIKZ_UI_DRAW_SHAPE_H
#define TIKZ_UI_DRAW_SHAPE_H

#include "tikzui_export.h"

#include <QColor>
#include <QPainterPath>
#include <QVector>

class QPainter;

namespace tikz {
namespace core {
    class Style;
}

namespace ui {

/**
 * A single path that is filled, drawn with a line, or both.
 *
 * All items in the scene consist of a list of DrawShape%s. The list describes what
 * to draw, but does not depend on how it is drawn.
 */
struct TIKZKITUI_EXPORT DrawShape
{
    // same as in PDF: corners with a miter longer than 10 line widths are beveled
    static constexpr qreal miterLimit = 10.0;

    QPainterPath path;

    // both are transparent by default, i.e. nothing is drawn
    QColor fillColor = Qt::transparent;
    QColor strokeColor = Qt::transparent;

    qreal strokeWidth = 1.0;
    // the unit of strokeWidth is pixels, independent of the zoom
    bool cosmetic = false;
    Qt::PenCapStyle capStyle = Qt::FlatCap;
    Qt::PenJoinStyle joinStyle = Qt::SvgMiterJoin;
    // in multiples of strokeWidth, empty for solid lines
    QVector<qreal> dashPattern;

    qreal opacity = 1.0;

    bool operator==(const DrawShape & other) const;
    bool operator!=(const DrawShape & other) const { return !(*this == other); }
};

using DrawShapes = QVector<DrawShape>;

/**
 * Returns the opaque version of @p color, or @p color itself if it is completely
 * transparent. Used where TikZ does not apply the opacity of the color.
 */
QColor withoutAlpha(const QColor & color);

/**
 * Returns the filled area of @p path with the colors of @p style. The list is empty
 * if there is nothing to fill.
 */
DrawShapes filledPath(const QPainterPath & path, const tikz::core::Style * style);

/**
 * Returns the line along @p path with the pen of @p style. A double line consists of
 * two shapes.
 */
DrawShapes strokedPath(const QPainterPath & path, const tikz::core::Style * style);

/**
 * Draw all @p shapes with @p painter.
 */
TIKZKITUI_EXPORT void paintShapes(QPainter * painter, const DrawShapes & shapes);

}
}

#endif // TIKZ_UI_DRAW_SHAPE_H

// kate: indent-width 4; replace-tabs on;
