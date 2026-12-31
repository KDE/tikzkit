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

#ifndef TIKZ_UI_QUICK_SHAPES_H
#define TIKZ_UI_QUICK_SHAPES_H

#include "tikzui_export.h"
#include "DrawShape.h"

#include <QVariantList>

namespace tikz {
namespace ui {

/**
 * Convert @p shapes to a list for QML, see DrawShapes.qml.
 *
 * Lines are converted to filled outlines, if Qt Quick draws them wrong: transparent
 * lines are darker where they cross themselves, and corners with a long miter are not
 * beveled. All other lines stay as they are, since thin outlines look uneven.
 */
TIKZKITUI_EXPORT QVariantList quickShapes(const DrawShapes & shapes);

}
}

#endif // TIKZ_UI_QUICK_SHAPES_H

// kate: indent-width 4; replace-tabs on;
