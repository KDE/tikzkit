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

#ifndef TIKZ_UI_MOUSE_EVENT_H
#define TIKZ_UI_MOUSE_EVENT_H

#include <QPoint>
#include <QPointF>

namespace tikz {
namespace ui {

class Renderer;

/**
 * Mouse event in the scene, see TikzScene. The left mouse button is pressed, except for
 * mouse moves without a button and for context menus. By default, events are accepted.
 */
struct MouseEvent
{
    QPointF scenePos;
    QPoint globalPos;
    Qt::KeyboardModifiers modifiers = Qt::NoModifier;
    // the view that sent this event
    Renderer * view = nullptr;
    bool accepted = true;
};

}
}

#endif // TIKZ_UI_MOUSE_EVENT_H

// kate: indent-width 4; replace-tabs on;
