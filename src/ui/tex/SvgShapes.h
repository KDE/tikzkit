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

#ifndef TEX_SVG_SHAPES_H
#define TEX_SVG_SHAPES_H

#include "DrawShape.h"

class QSvgRenderer;

namespace tex {

/**
 * Returns all shapes in the SVG image of @p renderer, in the coordinates of its view
 * box. The images created by TexGenerator only consist of filled paths and lines,
 * other contents such as bitmaps is ignored.
 */
tikz::ui::DrawShapes svgShapes(QSvgRenderer * renderer);

}

#endif // TEX_SVG_SHAPES_H

// kate: indent-width 4; replace-tabs on;
