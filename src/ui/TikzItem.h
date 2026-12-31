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

#ifndef TIKZ_UI_ITEM_H
#define TIKZ_UI_ITEM_H

#include "tikzui_export.h"
#include "DrawShape.h"

#include <QObject>
#include <QPointF>
#include <QVariantList>

class QKeyEvent;

namespace tikz {
namespace ui {
    class TikzScene;
    struct MouseEvent;
}
}

/**
 * Base class of all items in the TikzScene.
 *
 * An item provides a list of shapes, which are drawn at pos() with rotation().
 * The y axis points upwards as in TikZ.
 */
class TIKZKITUI_EXPORT TikzItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QPointF pos READ pos NOTIFY geometryChanged)
    Q_PROPERTY(qreal rotation READ rotation NOTIFY geometryChanged)
    Q_PROPERTY(qreal zValue READ zValue CONSTANT)
    Q_PROPERTY(bool hasFixedSize READ hasFixedSize CONSTANT)
    Q_PROPERTY(QVariantList shapes READ quickShapes NOTIFY shapesChanged)

    public:
        /**
         * Constructor. Items with a higher @p zValue are drawn above others.
         */
        explicit TikzItem(qreal zValue = 0.0);

        /**
         * Destructor. Removes the item from its scene.
         */
        virtual ~TikzItem();

        /**
         * Returns the scene this item was added to, or null.
         */
        tikz::ui::TikzScene * scene() const;

    //
    // geometry
    //
    public:
        /**
         * Returns the position in scene coordinates.
         */
        QPointF pos() const;

        /**
         * Returns the rotation in degree.
         */
        qreal rotation() const;

        /**
         * Returns the z value passed in the constructor.
         */
        qreal zValue() const;

        /**
         * Returns true, if the size on screen does not depend on the zoom. In this
         * case, the unit of the item coordinates is pixels. Default: false.
         */
        virtual bool hasFixedSize() const;

        /**
         * Returns the shapes to draw in item coordinates.
         */
        const tikz::ui::DrawShapes & shapes() const;

        /**
         * Returns true, if @p point in item coordinates reacts to the mouse.
         * By default, items do not react to the mouse.
         */
        virtual bool contains(const QPointF & point) const;

        /**
         * Map @p point from item to scene coordinates.
         * @warning This does not work for items with a fixed size.
         */
        QPointF mapToScene(const QPointF & point) const;

        /**
         * Map @p scenePos to item coordinates. @p pixelsPerPoint of the view is only
         * used for items with a fixed size.
         */
        QPointF mapFromScene(const QPointF & scenePos, const QPointF & pixelsPerPoint) const;

    protected:
        void setPos(const QPointF & pos);
        void setRotation(qreal rotation);

    //
    // selection and hovering
    //
    public:
        /**
         * Returns true, if the user can select this item. Default: false.
         */
        virtual bool isSelectable() const;

        /**
         * Returns true, if this item is selected.
         */
        bool isSelected() const;

        /**
         * Select this item in addition to all others, or unselect it.
         */
        void setSelected(bool selected);

        /**
         * Returns @p true, if the mouse is above this item.
         * If the item isSelected(), isHovered() returns @p false.
         */
        bool isHovered() const;

    //
    // mouse and key events, called by TikzScene
    //
    public:
        /**
         * If the item is selectable, select it, otherwise ignore the event.
         * If the event is accepted, the item gets all events until the button is
         * released.
         */
        virtual void mousePressEvent(tikz::ui::MouseEvent * event);

        virtual void mouseMoveEvent(tikz::ui::MouseEvent * event);

        /**
         * If the mouse did not move, and the item is selectable, select only this
         * item, or toggle its selection if the control key is pressed.
         */
        virtual void mouseReleaseEvent(tikz::ui::MouseEvent * event);

        /**
         * This is the second press event of a double click.
         * By default, this is the same as mousePressEvent().
         */
        virtual void mouseDoubleClickEvent(tikz::ui::MouseEvent * event);

        /**
         * Show a context menu. By default, the event is ignored.
         */
        virtual void contextMenuEvent(tikz::ui::MouseEvent * event);

        /**
         * A key was pressed while this item gets the mouse events.
         * By default, the event is ignored.
         */
        virtual void keyPressEvent(QKeyEvent * event);

    Q_SIGNALS:
        void geometryChanged();
        void shapesChanged();

    protected:
        /**
         * Returns the shapes to draw. Call updateShapes(), if they change after the
         * item was added to the scene.
         */
        virtual tikz::ui::DrawShapes createShapes() const = 0;

        /**
         * Update shapes() with the result of createShapes().
         */
        void updateShapes();

    private:
        friend class tikz::ui::TikzScene;
        void setHovered(bool hovered);
        QVariantList quickShapes() const;

        tikz::ui::TikzScene * m_scene = nullptr;
        QPointF m_pos;
        qreal m_rotation = 0.0;
        const qreal m_zValue;
        bool m_selected = false;
        bool m_hovered = false;
        tikz::ui::DrawShapes m_shapes;
};

/**
 * Item that shows arbitrary shapes, and ignores the mouse.
 */
class ShapeItem : public TikzItem
{
    Q_OBJECT

    public:
        /**
         * Constructor. For @p hasFixedSize, see TikzItem::hasFixedSize().
         */
        explicit ShapeItem(qreal zValue, bool hasFixedSize = false);

        void setShapes(const tikz::ui::DrawShapes & shapes);
        using TikzItem::setPos;

        bool hasFixedSize() const override;

    protected:
        tikz::ui::DrawShapes createShapes() const override;

    private:
        const bool m_hasFixedSize;
        tikz::ui::DrawShapes m_newShapes;
};

#endif // TIKZ_UI_ITEM_H

// kate: indent-width 4; replace-tabs on;
