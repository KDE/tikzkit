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

import QtQuick
import QtQuick.Shapes

/**
 * Draws a list of shapes, see quickShapes() in QuickShapes.h.
 */
Repeater {
    id: root

    // pixels per unit, only used for lines with a cosmetic pen
    property real scaleFactor: 1.0

    Shape {
        required property var modelData

        preferredRendererType: Shape.CurveRenderer

        // a shape has either a fill color or a stroke color
        readonly property bool isLine: modelData.strokeColor !== undefined

        ShapePath {
            fillColor: isLine ? "transparent" : modelData.fillColor
            fillRule: modelData.windingFill ? ShapePath.WindingFill : ShapePath.OddEvenFill
            strokeColor: isLine ? modelData.strokeColor : "transparent"
            strokeWidth: isLine ? modelData.strokeWidth / (modelData.cosmetic ? root.scaleFactor : 1.0) : -1
            strokeStyle: isLine && modelData.dashPattern.length > 0 ? ShapePath.DashLine : ShapePath.SolidLine
            dashPattern: isLine ? modelData.dashPattern : []
            capStyle: isLine ? modelData.capStyle : ShapePath.FlatCap
            joinStyle: isLine ? modelData.joinStyle : ShapePath.MiterJoin
            miterLimit: 10
            PathSvg { path: modelData.path }
        }
    }
}

// kate: indent-width 4; replace-tabs on;
