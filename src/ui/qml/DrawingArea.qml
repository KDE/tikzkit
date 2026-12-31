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

/**
 * Draws all items of a scene.
 */
Item {
    id: root

    // model with all items, see TikzScene
    property var scene: null

    // position of the scene coordinate (0, 0)
    property point origin

    property point pixelsPerPoint: Qt.point(1, 1)

    clip: true

    Repeater {
        model: root.scene

        // see TikzItem
        Item {
            id: delegate
            required property QtObject item
            readonly property point scaling: item.hasFixedSize ? Qt.point(1, 1) : root.pixelsPerPoint

            x: root.origin.x + item.pos.x * root.pixelsPerPoint.x
            y: root.origin.y - item.pos.y * root.pixelsPerPoint.y
            z: item.zValue
            transform: [
                Rotation { angle: delegate.item.rotation },
                // the y axis of TikZ points upwards
                Scale { xScale: delegate.scaling.x; yScale: -delegate.scaling.y }
            ]

            DrawShapes {
                scaleFactor: delegate.scaling.x
                model: delegate.item.shapes
            }
        }
    }
}

// kate: indent-width 4; replace-tabs on;
