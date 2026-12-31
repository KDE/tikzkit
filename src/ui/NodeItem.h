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

#ifndef TIKZ_UI_NODE_ITEM_H
#define TIKZ_UI_NODE_ITEM_H

#include "tikzui_export.h"

#include "TikzItem.h"

#include <tikz/core/Node.h>

namespace tikz {

namespace core {
    class Style;
}

namespace ui {

class DocumentPrivate;
class NodeItemPrivate;

class TIKZKITUI_EXPORT NodeItem : public TikzItem
{
    Q_OBJECT

    public:
        /**
         * Constructor for @p node.
         */
        explicit NodeItem(tikz::core::Node * node);

        /**
         * Destructor
         */
        virtual ~NodeItem();

        /**
         * Returns the associated document, if available.
         */
        DocumentPrivate * document() const;

        /**
         * Returns the pointer to the associated Node.
         */
        tikz::core::Node * node();

        /**
         * Returns node().uid();
         */
        tikz::core::Uid uid() const;

        /**
         * Returns the style of this node.
         * This is the same as node().style().
         */
        tikz::core::Style* style() const;

        /**
         * Set the position of the associated Node to @p pos.
         */
        void setPos(const tikz::Pos & pos);

    //
    // anchor methods
    //
    public:
        /**
         * Returns the list of supported anchors depending on the Node's current shape.
         */
        QStringList supportedAnchors() const;

        /**
         * Returns the @p anchor in scene coordinates.
         */
        tikz::Pos anchor(const QString & anchor) const;

        /**
         * Returns the contact point of this node's shape for the requested
         * @p anchor and angle @p rad in scene coordinates.
         * @param anchor the anchor
         * @param rad the angle in rad
         */
        QPointF contactPoint(const QString & anchor, qreal rad) const;

        /**
         * Returns the rect of this shape.
         * Node properties such as scaling and minimum size is included.
         * However, the style()->outerSep() is NOt included.
         */
        QRectF shapeRect() const;

        /**
         * Returns the rect of the text. It is empty until LaTeX created the text.
         */
        QRectF textRect() const;

    //
    // reimplemented from TikzItem
    //
    public:
        /**
         * Nodes can be selected.
         */
        bool isSelectable() const override;

        /**
         * Returns true, if @p point is inside the node including its line.
         */
        bool contains(const QPointF & point) const override;

        /**
         * Move this node, and all other selected nodes.
         */
        void mouseMoveEvent(MouseEvent * event) override;

        /**
         * Finish moving nodes.
         */
        void mouseReleaseEvent(MouseEvent * event) override;

        /**
         * Escape cancels moving nodes.
         */
        void keyPressEvent(QKeyEvent * event) override;

    protected:
        DrawShapes createShapes() const override;

    Q_SIGNALS:
        /**
         * This signal is emitted whenever this node changes, e.g. its style.
         */
        void changed();

    private Q_SLOTS:
        /**
         * Called when the position, style or text of the node changed.
         */
        void updateNode();

    private:
        NodeItemPrivate * const d;
};

}
}

#endif // TIKZ_UI_NODE_ITEM_H

// kate: indent-width 4; replace-tabs on;
