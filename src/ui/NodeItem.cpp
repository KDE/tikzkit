/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013 Dominik Haumann <dhaumann@kde.org>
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

#include "NodeItem.h"

#include "AbstractShape.h"
#include "DocumentPrivate.h"
#include "MouseEvent.h"
#include "NodeText.h"
#include "TikzScene.h"

#include <tikz/core/Style.h>
#include <tikz/core/Transaction.h>

#include <QKeyEvent>

#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace tikz {
namespace ui {

class NodeItemPrivate
{
    public:
        tikz::core::Node * node = nullptr;
        std::unique_ptr<NodeText> text;
        std::unique_ptr<AbstractShape> shape;

        // while moving nodes: all moved nodes with their positions before
        std::unique_ptr<tikz::core::Transaction> moveTransaction;
        std::vector<std::pair<NodeItem *, QPointF>> startPositions;
};

NodeItem::NodeItem(tikz::core::Node * node)
    : TikzItem()
    , d(new NodeItemPrivate())
{
    d->node = node;
    d->shape.reset(createShape(node->style()->shape(), this));

    connect(node, &tikz::core::Node::changed, this, &NodeItem::updateNode);
    d->text.reset(new NodeText(this));

    TikzItem::setPos(node->pos());
    setRotation(style()->rotation());
}

NodeItem::~NodeItem()
{
    delete d;
}

DocumentPrivate * NodeItem::document() const
{
    Q_ASSERT(qobject_cast<DocumentPrivate*>(d->node->document()) != nullptr);
    return qobject_cast<DocumentPrivate*>(d->node->document());
}

tikz::core::Node * NodeItem::node()
{
    return d->node;
}

tikz::core::Uid NodeItem::uid() const
{
    return d->node->uid();
}

tikz::core::Style* NodeItem::style() const
{
    return d->node->style();
}

void NodeItem::setPos(const tikz::Pos & pos)
{
    d->node->setPos(pos);
}

QStringList NodeItem::supportedAnchors() const
{
    return d->shape->supportedAnchors();
}

tikz::Pos NodeItem::anchor(const QString & anchor) const
{
    return mapToScene(d->shape->anchorPos(anchor));
}

QPointF NodeItem::contactPoint(const QString & anchor, qreal rad) const
{
    // adapt angle to account for the self rotation of this node
    rad -= rotation() * M_PI / 180.0;

    return mapToScene(d->shape->contactPoint(anchor, rad));
}

QRectF NodeItem::shapeRect() const
{
    const QRectF textRect = d->text->textRect();
    const tikz::Value innerSep = style()->innerSep();

    qreal w = textRect.width() + 2.0 * innerSep.toPoint();
    qreal h = textRect.height() + 2.0 * innerSep.toPoint();

    // extend rect, if minimum size is set
    if (w < style()->minimumWidth().toPoint()) {
        w = style()->minimumWidth().toPoint();
    }

    if (h < style()->minimumHeight().toPoint()) {
        h = style()->minimumHeight().toPoint();
    }

    QRectF rect(-w/2, -h/2, w, h);
    d->shape->adjustShapeRect(textRect, rect);

    // center shape rect at (0, 0)
    rect.moveCenter(QPointF(0, 0));
    return rect;
}

QRectF NodeItem::textRect() const
{
    return d->text->textRect();
}

bool NodeItem::isSelectable() const
{
    return true;
}

bool NodeItem::contains(const QPointF & point) const
{
    return d->shape->outline().contains(point);
}

void NodeItem::mouseMoveEvent(MouseEvent * event)
{
    const QPointF delta = event->scenePos - scene()->mousePressPos();
    if (!d->moveTransaction) {
        if (delta.isNull()) {
            return;
        }
        d->moveTransaction.reset(new tikz::core::Transaction(document(), QStringLiteral("Move Node")));
        d->startPositions = {{this, pos()}};
        for (TikzItem * item : scene()->selectedItems()) {
            auto node = qobject_cast<NodeItem *>(item);
            if (node && node != this) {
                d->startPositions.push_back({node, node->pos()});
            }
        }
    }

    for (const auto & [node, startPos] : d->startPositions) {
        node->setPos(startPos + delta);
    }
}

void NodeItem::mouseReleaseEvent(MouseEvent * event)
{
    if (d->moveTransaction) {
        d->startPositions.clear();
        d->moveTransaction.reset();
    } else {
        TikzItem::mouseReleaseEvent(event);
    }
}

void NodeItem::keyPressEvent(QKeyEvent * event)
{
    if (event->key() == Qt::Key_Escape && d->moveTransaction) {
        // restore all nodes, and ignore the mouse until the button is released
        d->startPositions.clear();
        d->moveTransaction->cancel();
        event->accept();
    } else {
        event->ignore();
    }
}

DrawShapes NodeItem::createShapes() const
{
    const QPainterPath path = d->shape->shape();
    return filledPath(path, style()) + strokedPath(path, style()) + d->text->shapes();
}

void NodeItem::updateNode()
{
    if (style()->shape() != d->shape->type()) {
        d->shape.reset(createShape(style()->shape(), this));
    }

    TikzItem::setPos(d->node->pos());
    setRotation(style()->rotation());
    updateShapes();

    Q_EMIT changed();
}

}
}

// kate: indent-width 4; replace-tabs on;
