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
import TikzKit

/**
 * The drawing area with grid and rulers. The Renderer sets all properties.
 */
Item {
    readonly property int rulerSize: 16

    Grid {
        objectName: "grid"
        anchors.fill: drawingArea
    }

    DrawingArea {
        id: drawingArea
        objectName: "drawingArea"
        anchors { fill: parent; leftMargin: rulerSize; topMargin: rulerSize }
    }

    // The software renderer of Qt Quick does not clip items that are completely outside
    // of the drawing area. Therefore, the rulers and the corner are drawn above them.
    Rectangle {
        objectName: "corner"
        width: rulerSize
        height: rulerSize
    }

    Ruler {
        objectName: "horizontalRuler"
        orientation: Qt.Horizontal
        anchors { left: drawingArea.left; right: parent.right; top: parent.top }
        height: rulerSize
    }

    Ruler {
        objectName: "verticalRuler"
        orientation: Qt.Vertical
        anchors { left: parent.left; top: drawingArea.top; bottom: parent.bottom }
        width: rulerSize
    }
}

// kate: indent-width 4; replace-tabs on;
