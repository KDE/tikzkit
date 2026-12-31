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
#include "MouseEvent.h"
#include "PathRenderer.h"
#include "PathSelection.h"
#include "TikzScene.h"

#include <tikz/core/Path.h>
#include <tikz/core/Style.h>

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

PathItem::PathItem(tikz::core::Path * path)
    : TikzItem()
    , d(new PathPrivate())
{
    d->path = path;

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
    d->dirty = true;
    updateShapes();
}

DrawShapes PathItem::createShapes() const
{
    d->updateCache(document());

    DrawShapes shapes;
    if (isHovered()) {
        DrawShape line;
        line.path = d->hoverPath;
        line.strokeColor = Qt::darkBlue;
        line.cosmetic = true;

        DrawShape area;
        area.path = d->hoverPath;
        area.fillColor = QColor(148, 202, 239);
        shapes = {line, area};
    }
    return shapes + d->renderer.shapes();
}

bool PathItem::isSelectable() const
{
    return true;
}

bool PathItem::contains(const QPointF & point) const
{
    d->updateCache(document());
    return d->shapePath.contains(point);
}

void PathItem::mousePressEvent(MouseEvent * event)
{
    // first select this path
    TikzItem::mousePressEvent(event);

    if (isSelected()) {
        document()->pathSelection()->setActiveSegment(geometry().segmentAt(event->scenePos));
    }
}

void PathItem::mouseDoubleClickEvent(MouseEvent * event)
{
    TikzItem::mouseDoubleClickEvent(event);

    // no path is active, if several items are selected
    PathSelection * selection = document()->pathSelection();
    if (selection->path() == path()) {
        selection->setActiveSegment(geometry().segmentAt(event->scenePos));
        selection->insertPoint(event->scenePos);
    }
}

void PathItem::contextMenuEvent(MouseEvent * event)
{
    scene()->setSelectedItems({this});

    PathSelection * selection = document()->pathSelection();
    const int segment = geometry().segmentAt(event->scenePos);
    if (selection->activeSegment() != segment) {
        selection->setActiveSegment(segment);
    }
    Q_EMIT contextMenuRequested(event);
}

}
}

// kate: indent-width 4; replace-tabs on;
