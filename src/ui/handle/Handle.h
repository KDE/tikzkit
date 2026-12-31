/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013-2014 Dominik Haumann <dhaumann@kde.org>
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

#ifndef TIKZ_UI_HANDLE_H
#define TIKZ_UI_HANDLE_H

#include "TikzItem.h"

namespace tikz {
namespace ui {

class Renderer;

/**
 * Handles are small rectangles or circles to modify an item with the mouse. Their size
 * does not depend on the zoom.
 */
class Handle : public TikzItem
{
    Q_OBJECT

    public:
        enum Position {
            TopLeftCorner = 0,
            TopRightCorner,
            BottomLeftCorner,
            BottomRightCorner,

            LeftBorder,
            TopBorder,
            RightBorder,
            BottomBorder,

            ResizePos,

            Center,

            UserPos
        };

        enum Type {
            MoveHandle,
            ResizeHandle,
            RotateHandle,
            AnchorHandle
        };

    public:
        /**
         * Constructor. By default, handles are above paths and nodes.
         */
        Handle(Type type, Position position, qreal zValue = 10.0);

        /**
         * Get the handle position.
         */
        Position handlePos() const;

        /**
         * Get the handle type.
         */
        Type handleType() const;

        // the owner of the handle moves it
        using TikzItem::setPos;
        using TikzItem::setRotation;

    //
    // signals
    //
    Q_SIGNALS:
        /**
         * This signal is emitted while dragging the handle. The mouse is at @p pos in
         * scene coordinates of @p view.
         */
        void positionChanged(tikz::ui::Handle * handle, const QPointF & pos, tikz::ui::Renderer * view);

        /**
         * This signal is emitted when the mouse button is pressed on the handle.
         */
        void mousePressed(tikz::ui::Handle * handle, const QPointF & pos, tikz::ui::Renderer * view);

        /**
         * This signal is emitted when the mouse button is released again.
         */
        void mouseReleased(tikz::ui::Handle * handle, const QPointF & pos, tikz::ui::Renderer * view);

    //
    // reimplemented from TikzItem
    //
    public:
        bool hasFixedSize() const override;
        bool contains(const QPointF & point) const override;
        void mousePressEvent(MouseEvent * event) override;
        void mouseMoveEvent(MouseEvent * event) override;
        void mouseReleaseEvent(MouseEvent * event) override;

    protected:
        /**
         * Returns a shape filled with @p color. If the mouse is above the handle, the
         * color is always yellow.
         */
        DrawShape rectangle(const QColor & color) const;
        DrawShape circle(const QColor & color) const;

    private:
        DrawShape handleShape(const QPainterPath & path, const QColor & color) const;

    private:
        const Type m_type;
        const Position m_position;
};

}
}

#endif // TIKZ_UI_HANDLE_H

// kate: indent-width 4; replace-tabs on;
