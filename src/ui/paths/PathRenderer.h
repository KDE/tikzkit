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

#ifndef TIKZ_UI_PATH_RENDERER_H
#define TIKZ_UI_PATH_RENDERER_H

#include "PathGeometry.h"

#include <memory>

class AbstractArrow;
class QPainter;

namespace tikz {
namespace core {
class Style;
}

namespace ui {

/**
 * Draws a path with its style: filled area, line and arrow tips.
 *
 * Similar to PathGeometry, this class does not know the graphics scene. It only
 * needs a QPainter in scene coordinates.
 */
class PathRenderer
{
public:
    /**
     * Constructor.
     */
    PathRenderer();

    /**
     * Destructor.
     */
    ~PathRenderer();

    /**
     * Set the path to @p data with @p style. The @p style must be valid as long as
     * the path is drawn. Call this function again whenever something changes.
     */
    void update(const tikz::core::PathData & data, tikz::core::Style * style,
                const PathGeometry::BorderFunction & border);

    /**
     * Returns the course of the path, already shortened for the arrow tips.
     */
    const PathGeometry & geometry() const;

    /**
     * Returns the area around the line and the arrow tips with a margin of
     * @p margin / 2 on each side.
     */
    QPainterPath outline(const tikz::Value & margin) const;

    /**
     * Returns true, if the path is filled.
     */
    bool isFilled() const;

    /**
     * Draw the path with @p painter.
     */
    void paint(QPainter * painter) const;

private:
    tikz::core::Style * m_style = nullptr;
    PathGeometry m_geometry;
    std::unique_ptr<AbstractArrow> m_arrowTail;
    std::unique_ptr<AbstractArrow> m_arrowHead;
};

}
}

#endif // TIKZ_UI_PATH_RENDERER_H

// kate: indent-width 4; replace-tabs on;
