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

#include "PathTool.h"
#include "AnchorManager.h"
#include "DocumentPrivate.h"
#include "PathGeometry.h"
#include "PathHandle.h"
#include "PathItem.h"

#include <tikz/core/Path.h>
#include <tikz/core/Transaction.h>

#include <QGraphicsScene>

namespace tikz {
namespace ui {

PathTool::PathTool(tikz::ui::PathItem * path, QGraphicsScene * scene)
    : AbstractTool(path->document(), scene)
    , m_path(path)
    , m_anchorManager(new AnchorManager(scene, path->document(), this))
{
    updateHandles();

    connect(m_path, &PathItem::changed, this, &PathTool::updateHandles);
}

PathTool::~PathTool()
{
    qDeleteAll(m_handles);
    m_handles.clear();
}

void PathTool::mouseMoveEvent(QGraphicsSceneMouseEvent * event)
{
    Q_UNUSED(event)
}

void PathTool::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
    Q_UNUSED(event)
}

void PathTool::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
    Q_UNUSED(event)
}

void PathTool::updateHandles()
{
    const int pointCount = m_path->path()->data().pointCount();
    if (m_handles.size() != pointCount) {
        qDeleteAll(m_handles);
        m_handles.clear();
        for (int i = 0; i < pointCount; ++i) {
            auto handle = new PathHandle(PathHandle::Point, i);
            m_handles.append(handle);
            scene()->addItem(handle);
            connect(handle, &Handle::positionChanged, this, &PathTool::handleMoved);
            connect(handle, &Handle::mousePressed, this, &PathTool::handleMousePressed);
            connect(handle, &Handle::mouseReleased, this, &PathTool::handleMouseReleased);
        }
    }

    for (PathHandle * handle : std::as_const(m_handles)) {
        handle->setPos(m_path->geometry().pointPos(handle->index()));
    }
}

void PathTool::handleMoved(Handle * handle, const QPointF & scenePos, QGraphicsView * view)
{
    const int index = static_cast<PathHandle *>(handle)->index();
    tikz::core::PathData data = m_path->path()->data();
    data.setPoint(index, m_anchorManager->snappedPos(scenePos, view));
    m_path->path()->setData(data);
}

void PathTool::handleMousePressed(Handle * handle, const QPointF & scenePos, QGraphicsView * view)
{
    Q_UNUSED(handle)
    Q_UNUSED(scenePos)
    Q_UNUSED(view)

    m_transaction.reset(new tikz::core::Transaction(document(), "Move Point"));
    m_anchorManager->addAllNodes();
}

void PathTool::handleMouseReleased(Handle * handle, const QPointF & scenePos, QGraphicsView * view)
{
    Q_UNUSED(handle)
    Q_UNUSED(scenePos)
    Q_UNUSED(view)

    m_anchorManager->clear();
    m_transaction.reset();
}

}
}

// kate: indent-width 4; replace-tabs on;
