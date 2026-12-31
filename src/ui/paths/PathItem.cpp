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

#include "PathItem.h"

#include "DocumentPrivate.h"
#include "NodeItem.h"
#include "PathRenderer.h"
#include "PathSelection.h"

#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>

#include <QGraphicsScene>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>

namespace tikz {
namespace ui {

class PathPrivate
{
    public:
        tikz::core::Path * path;

        // everything below depends on the path, its style and its nodes, and is
        // computed by updateCache() if required
        bool dirty = true;
        PathRenderer renderer;
        QPainterPath hoverPath;
        QPainterPath shapePath;

        void updateCache(DocumentPrivate * doc)
        {
            if (! dirty) {
                return;
            }
            dirty = false;

            renderer.update(path->data(), path->style(), doc->nodeBorderFunction());

            hoverPath = renderer.outline(1.0_mm);
            shapePath = renderer.outline(2.0_mm);
            if (renderer.isFilled()) {
                shapePath = shapePath.united(renderer.geometry().path());
            }
        }
};

PathItem::PathItem(tikz::core::Path * path, QGraphicsItem * parent)
    : TikzItem(parent)
    , d(new PathPrivate())
{
    d->path = path;

    // setPos needed?
    setPos(0, 0);

    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setCacheMode(QGraphicsItem::DeviceCoordinateCache);

    // forward changed() signal
    connect(d->path, SIGNAL(changed()), this, SLOT(slotUpdate()));
    connect(d->path, SIGNAL(changed()), this, SIGNAL(changed()));
}

PathItem::~PathItem()
{
    delete d;
}

DocumentPrivate * PathItem::document() const
{
    Q_ASSERT(qobject_cast<DocumentPrivate*>(d->path->document()) != nullptr);
    return qobject_cast<DocumentPrivate*>(d->path->document());
}

int PathItem::type() const
{
    return UserType + 3;
}

tikz::core::Path * PathItem::path() const
{
    return d->path;
}

tikz::core::Uid PathItem::uid() const
{
    return d->path->uid();
}

tikz::core::Style* PathItem::style() const
{
    return d->path->style();
}

const PathGeometry & PathItem::geometry() const
{
    d->updateCache(document());
    return d->renderer.geometry();
}

void PathItem::slotUpdate()
{
    // propagate change in geometry
    prepareGeometryChange();

    // mark as dirty
    d->dirty = true;

    // absolutely necessary to request repaint
    update();
}

void PathItem::paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget)
{
    Q_UNUSED(widget);
    Q_UNUSED(option);

    d->updateCache(document());

    if (isHovered()) {
        painter->save();
        painter->setRenderHints(QPainter::Antialiasing);
        QPen p(Qt::darkBlue);
        p.setWidth(0);
        painter->setPen(p);
        painter->drawPath(d->hoverPath);
        painter->fillPath(d->hoverPath, QColor(148, 202, 239));
        painter->restore();
    }

    paintShapes(painter, d->renderer.shapes());
}

void PathItem::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
    // first select this path
    TikzItem::mousePressEvent(event);

    if (event->button() == Qt::LeftButton && isSelected()) {
        document()->pathSelection()->setActiveSegment(geometry().segmentAt(event->scenePos()));
    }
}

void PathItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
    TikzItem::mouseDoubleClickEvent(event);

    // no path is active, if several items are selected
    PathSelection * selection = document()->pathSelection();
    if (event->button() == Qt::LeftButton && selection->path() == path()) {
        selection->setActiveSegment(geometry().segmentAt(event->scenePos()));
        selection->insertPoint(event->scenePos());
        event->accept();
    }
}

void PathItem::contextMenuEvent(QGraphicsSceneContextMenuEvent * event)
{
    if (!isSelected() || scene()->selectedItems().size() != 1) {
        scene()->clearSelection();
        setSelected(true);
    }

    PathSelection * selection = document()->pathSelection();
    const int segment = geometry().segmentAt(event->scenePos());
    if (selection->activeSegment() != segment) {
        selection->setActiveSegment(segment);
    }

    Q_EMIT contextMenuRequested(event);
    event->accept();
}

QRectF PathItem::boundingRect() const
{
    d->updateCache(document());

    return d->hoverPath.boundingRect().adjusted(-0.05, -0.05, 0.05, 0.05);
}

QPainterPath PathItem::shape() const
{
    d->updateCache(document());

    return d->shapePath;
}

bool PathItem::contains(const QPointF & point) const
{
    d->updateCache(document());

    return d->hoverPath.contains(point)
        || (d->renderer.isFilled() && d->renderer.geometry().path().contains(point));
}

}
}

// kate: indent-width 4; replace-tabs on;
