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
#include "PathOperations.h"
#include "PathSelection.h"
#include "Renderer.h"

#include <tikz/core/Path.h>
#include <tikz/core/Transaction.h>

#include <QAction>
#include <QActionGroup>
#include <QGraphicsPathItem>
#include <algorithm>
#include <QGraphicsScene>
#include <QGraphicsSceneContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QPen>

namespace tikz {
namespace ui {

PathTool::PathTool(tikz::ui::PathItem * path, QGraphicsScene * scene)
    : AbstractTool(path->document(), scene)
    , m_path(path)
    , m_selection(path->document()->pathSelection())
    , m_highlight(new QGraphicsPathItem())
    , m_guides(new QGraphicsPathItem())
    , m_anchorManager(new AnchorManager(scene, path->document(), this))
    , m_startData(path->path()->data())
{
    // width independent of the zoom, above all paths and below all handles
    m_highlight->setPen(QPen(QColor(0, 110, 200, 70), 7));
    m_guides->setPen(QPen(QColor(0, 110, 200, 200), 1, Qt::DashLine));
    for (QGraphicsPathItem * item : {m_highlight, m_guides}) {
        QPen pen = item->pen();
        pen.setCosmetic(true);
        item->setPen(pen);
        item->setZValue(9.0);
        item->setAcceptedMouseButtons(Qt::NoButton);
        scene->addItem(item);
    }

    updateHandles();

    connect(m_path, &PathItem::changed, this, &PathTool::updateHandles);
    connect(m_path, &PathItem::contextMenuRequested, this, &PathTool::showContextMenu);
    connect(m_selection, &PathSelection::changed, this, &PathTool::updateHandles);
}

PathTool::~PathTool()
{
    qDeleteAll(m_handles);
    m_handles.clear();
    delete m_highlight;
    delete m_guides;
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

void PathTool::keyPressEvent(QKeyEvent * event)
{
    if (event->key() == Qt::Key_Escape && m_mousePressed) {
        // restore the path, and ignore the mouse until the button is released
        if (m_transaction) {
            m_anchorManager->clear();
            m_transaction->cancel();
            m_transaction.reset();
        }
        event->accept();
    } else if (event->key() == Qt::Key_Delete && m_selection->canRemovePoint() && !m_transaction) {
        m_selection->removePoint();
        event->accept();
    } else if (event->key() == Qt::Key_Escape && m_selection->activePoint() >= 0) {
        m_selection->setActivePoint(-1);
        event->accept();
    } else {
        event->ignore();
    }
}

std::vector<std::pair<PathHandle::Role, int>> PathTool::requiredHandles() const
{
    std::vector<std::pair<PathHandle::Role, int>> handles;
    const auto & data = m_path->path()->data();
    for (int i = 0; i < data.pointCount(); ++i) {
        handles.push_back({PathHandle::Point, i});
    }

    // the line that closes the path is not part of the data
    const int segment = m_selection->activeSegment();
    const int segmentCount = static_cast<int>(data.segments.size());
    if (segment >= 0 && segment < segmentCount) {
        const auto addBend = [&]() { handles.push_back({PathHandle::Bend, segment}); };
        const auto addControls = [&]() {
            handles.push_back({PathHandle::Control1, segment});
            handles.push_back({PathHandle::Control2, segment});
        };
        std::visit(tikz::core::Overloaded{
            [&](const tikz::core::LineSegment &) { addBend(); },
            [&](const tikz::core::HVLineSegment &) {},
            [&](const tikz::core::VHLineSegment &) {},
            [&](const tikz::core::BendSegment &) { addBend(); },
            [&](const tikz::core::InOutSegment &) { addControls(); },
            [&](const tikz::core::BezierSegment &) { addControls(); }
        }, data.segments[segment]);
    } else if (data.closed && segment == segmentCount) {
        handles.push_back({PathHandle::Bend, segment});
    }
    return handles;
}

void PathTool::updateHandles()
{
    const auto required = requiredHandles();
    const bool isSame = std::equal(required.begin(), required.end(), m_handles.begin(), m_handles.end(),
        [](const std::pair<PathHandle::Role, int> & lhs, const PathHandle * rhs) {
            return lhs.first == rhs->role() && lhs.second == rhs->index();
        });
    // never delete a handle that still processes mouse events
    if (!isSame && !m_mousePressed) {
        qDeleteAll(m_handles);
        m_handles.clear();
        for (const auto & [role, index] : required) {
            auto handle = new PathHandle(role, index);
            m_handles.append(handle);
            scene()->addItem(handle);
            connect(handle, &Handle::positionChanged, this, &PathTool::handleMoved);
            connect(handle, &Handle::mousePressed, this, &PathTool::handleMousePressed);
            connect(handle, &Handle::mouseReleased, this, &PathTool::handleMouseReleased);
        }
    }

    const PathGeometry & geometry = m_path->geometry();
    const auto & segments = geometry.segments();
    QPainterPath highlight;
    QPainterPath guides;
    const int activeSegment = m_selection->activeSegment();
    if (activeSegment >= 0 && activeSegment < static_cast<int>(segments.size())) {
        highlight = segments[activeSegment].path;
    }

    for (PathHandle * handle : std::as_const(m_handles)) {
        const int index = handle->index();
        if (handle->role() == PathHandle::Point) {
            if (index < m_path->path()->data().pointCount()) {
                handle->setPos(geometry.pointPos(index));
            }
            handle->setCurrent(index == m_selection->activePoint());
        } else if (index < static_cast<int>(segments.size())) {
            const auto & segment = segments[index];
            switch (handle->role()) {
                case PathHandle::Point: break;
                case PathHandle::Control1:
                    handle->setPos(segment.control1);
                    guides.moveTo(segment.start);
                    guides.lineTo(segment.control1);
                    break;
                case PathHandle::Control2:
                    handle->setPos(segment.control2);
                    guides.moveTo(segment.end);
                    guides.lineTo(segment.control2);
                    break;
                case PathHandle::Bend:
                    // the middle of a Bézier curve
                    handle->setPos((segment.start + 3 * segment.control1
                                    + 3 * segment.control2 + segment.end) / 8.0);
                    break;
            }
        }
    }
    m_highlight->setPath(highlight);
    m_guides->setPath(guides);
}

void PathTool::handleMoved(Handle * movedHandle, const QPointF & scenePos, QGraphicsView * view)
{
    if (!m_transaction) {
        return;
    }

    const auto handle = static_cast<PathHandle *>(movedHandle);
    const auto renderer = qobject_cast<Renderer *>(view);
    // same as in Renderer::snapAngle()
    const qreal angleStep = !renderer || renderer->snapAngle(1.0) == 0.0 ? 15.0 : 0.0;

    tikz::core::PathData data = m_path->path()->data();
    switch (handle->role()) {
        case PathHandle::Point:
            data.setPoint(handle->index(), m_anchorManager->snappedPos(scenePos, view));
            break;
        case PathHandle::Control1:
        case PathHandle::Control2: {
            QPointF pos = scenePos;
            if (renderer && std::holds_alternative<tikz::core::BezierSegment>(data.segments[handle->index()])) {
                pos = renderer->snapPos(tikz::Pos(pos).convertTo(tikz::Unit::Centimeter));
            }
            data = PathOperations::moveControlPoint(data, m_path->geometry(), handle->index(),
                                                    handle->role() == PathHandle::Control1, pos, angleStep);
            break;
        }
        case PathHandle::Bend: {
            // always start with the looseness the segment had before moving the mouse
            const PathGeometry geometry(m_startData, m_path->document()->nodeBorderFunction());
            data = PathOperations::bendSegment(m_startData, geometry, handle->index(), scenePos, angleStep);
            break;
        }
    }
    m_path->path()->setData(data);
}

void PathTool::handleMousePressed(Handle * pressedHandle, const QPointF & scenePos, QGraphicsView * view)
{
    Q_UNUSED(scenePos)
    Q_UNUSED(view)

    const auto handle = static_cast<PathHandle *>(pressedHandle);
    const bool isPoint = handle->role() == PathHandle::Point;

    // This may change the active segment and therefore its handles, which are
    // updated after releasing the mouse button.
    m_mousePressed = true;
    m_startData = m_path->path()->data();
    m_transaction.reset(new tikz::core::Transaction(document(), isPoint ? "Move Point" : "Change Curve"));
    m_selection->setActivePoint(isPoint ? handle->index() : -1);

    if (isPoint) {
        m_anchorManager->addAllNodes();
    }
}

void PathTool::handleMouseReleased(Handle * handle, const QPointF & scenePos, QGraphicsView * view)
{
    Q_UNUSED(handle)
    Q_UNUSED(scenePos)
    Q_UNUSED(view)

    m_anchorManager->clear();
    m_transaction.reset();

    // The handle that called this function may have to be deleted. This is only
    // possible after it processed the event.
    QMetaObject::invokeMethod(this, [this]() {
        if (!m_transaction) {
            m_mousePressed = false;
            updateHandles();
        }
    }, Qt::QueuedConnection);
}

void PathTool::showContextMenu(QGraphicsSceneContextMenuEvent * event)
{
    // use the point below the mouse, if there is one
    if (const QGraphicsView * view = viewForEvent(event)) {
        const QPoint viewPos = view->mapFromScene(event->scenePos());
        for (const PathHandle * handle : std::as_const(m_handles)) {
            const QTransform transform = handle->deviceTransform(view->viewportTransform());
            if (handle->role() == PathHandle::Point
                && transform.mapRect(handle->boundingRect()).contains(viewPos)) {
                m_selection->setActivePoint(handle->index());
                break;
            }
        }
    }

    auto menu = new QMenu(event->widget());
    menu->setObjectName("pathMenu");
    menu->setAttribute(Qt::WA_DeleteOnClose);

    const auto & data = m_path->path()->data();
    const int segment = m_selection->activeSegment();
    const auto currentType = segment >= 0 && segment < static_cast<int>(data.segments.size())
        ? segmentType(data.segments[segment]) : tikz::SegmentType::Line;

    const std::vector<std::pair<tikz::SegmentType, QString>> types = {
        {tikz::SegmentType::Line, "Straight Line"},
        {tikz::SegmentType::HVLine, "Horizontal, then Vertical"},
        {tikz::SegmentType::VHLine, "Vertical, then Horizontal"},
        {tikz::SegmentType::BendCurve, "Bent Curve"},
        {tikz::SegmentType::InOutCurve, "Curve with Angles"},
        {tikz::SegmentType::BezierCurve, QString::fromUtf8("Bézier Curve")}
    };
    auto group = new QActionGroup(menu);
    for (const auto & [type, text] : types) {
        QAction * action = menu->addAction(text);
        action->setObjectName(tikz::toString(type));
        action->setCheckable(true);
        action->setChecked(type == currentType);
        group->addAction(action);
        connect(action, &QAction::triggered, m_selection, [selection = m_selection, type = type]() {
            selection->convertSegment(type);
        });
    }

    menu->addSeparator();
    QAction * insertAction = menu->addAction("Insert Point");
    insertAction->setObjectName("insertPoint");
    connect(insertAction, &QAction::triggered, m_selection,
            [selection = m_selection, pos = event->scenePos()]() { selection->insertPoint(pos); });

    QAction * removeAction = menu->addAction("Delete Point");
    removeAction->setObjectName("removePoint");
    removeAction->setEnabled(m_selection->canRemovePoint());
    connect(removeAction, &QAction::triggered, m_selection, &PathSelection::removePoint);

    menu->addSeparator();
    QAction * closeAction = menu->addAction("Closed Path");
    closeAction->setObjectName("closed");
    closeAction->setCheckable(true);
    closeAction->setChecked(data.closed);
    connect(closeAction, &QAction::triggered, m_selection, &PathSelection::setClosed);

    menu->popup(event->screenPos());
}

}
}

// kate: indent-width 4; replace-tabs on;
