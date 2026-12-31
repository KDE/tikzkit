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

#include "DrawPathTool.h"
#include "AnchorManager.h"
#include "DocumentPrivate.h"
#include "MouseEvent.h"
#include "PathItem.h"
#include "PathRenderer.h"
#include "Renderer.h"
#include "TikzScene.h"

#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/Transaction.h>

#include <QKeyEvent>

#include <cmath>

namespace tikz {
namespace ui {

// distance in pixels to the first point to close the path
static constexpr qreal s_closeDistance = 8.0;

DrawPathTool::DrawPathTool(DocumentPrivate * doc, TikzScene * scene)
    : AbstractTool(doc, scene)
    , m_doc(doc)
    , m_anchorManager(new AnchorManager(scene, doc, this))
    , m_mousePos(doc)
{
    m_anchorManager->addAllNodes();

    // Undo and redo may delete the nodes that are used by the new path
    connect(doc, &tikz::core::ConfigObject::changed, this, &DrawPathTool::reset);
}

DrawPathTool::~DrawPathTool()
{
}

bool DrawPathTool::grabsEvents() const
{
    return true;
}

void DrawPathTool::reset()
{
    m_points.clear();
    m_willClose = false;
    updatePreview();

    m_anchorManager->clear();
    m_anchorManager->addAllNodes();
}

void DrawPathTool::updatePreview()
{
    if (m_points.empty()) {
        m_preview.reset();
        m_startCircle.reset();
        return;
    }

    if (!m_preview) {
        // above all paths and nodes, below the anchors
        m_preview.reset(new ShapeItem(9.0));
        scene()->addItem(m_preview.get());
        const bool hasFixedSize = true;
        m_startCircle.reset(new ShapeItem(9.0, hasFixedSize));
        scene()->addItem(m_startCircle.get());
    }

    tikz::core::PathData data(m_doc);
    data.start = m_points.front();
    for (size_t i = 1; i < m_points.size(); ++i) {
        data.segments.push_back(tikz::core::LineSegment{m_points[i]});
    }
    data.closed = m_willClose;
    if (!m_willClose && m_mousePos != m_points.back()) {
        data.segments.push_back(tikz::core::LineSegment{m_mousePos});
    }
    // a new path does not have any own style properties
    PathRenderer renderer;
    renderer.update(data, m_doc->style(), m_doc->nodeBorderFunction());
    DrawShapes shapes = renderer.shapes();
    for (DrawShape & shape : shapes) {
        shape.opacity *= 0.6;
    }
    m_preview->setShapes(shapes);

    DrawShape circle;
    const qreal radius = m_willClose ? 6.0 : 3.0;
    circle.path.addEllipse(QPointF(0, 0), radius, radius);
    circle.strokeColor = Qt::black;
    circle.fillColor = m_willClose ? Qt::yellow : Qt::green;
    circle.opacity = 0.6;
    m_startCircle->setPos(renderer.geometry().pointPos(0));
    m_startCircle->setShapes({circle});
}

bool DrawPathTool::isAtStart(const QPointF & scenePos, Renderer * view) const
{
    // a closed path requires at least three points
    if (m_points.size() < 3) {
        return false;
    }
    const QPointF distance = m_startCircle->mapFromScene(scenePos, view->pixelsPerPoint());
    return std::hypot(distance.x(), distance.y()) <= s_closeDistance;
}

void DrawPathTool::mouseMoveEvent(MouseEvent * event)
{
    m_mousePos = m_anchorManager->snappedPos(event->scenePos, event->view);
    m_willClose = isAtStart(event->scenePos, event->view);
    updatePreview();
}

void DrawPathTool::mousePressEvent(MouseEvent * event)
{
    if (isAtStart(event->scenePos, event->view)) {
        finish(true); // deletes this
        return;
    }

    m_mousePos = m_anchorManager->snappedPos(event->scenePos, event->view);
    if (m_points.empty() || m_points.back() != m_mousePos) {
        m_points.push_back(m_mousePos);
    }
    updatePreview();
}

void DrawPathTool::mouseDoubleClickEvent(MouseEvent * event)
{
    Q_UNUSED(event)

    // the first click already added the point
    finish(false); // deletes this
}

void DrawPathTool::keyPressEvent(QKeyEvent * event)
{
    event->accept();
    switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            finish(false); // deletes this
            break;
        case Qt::Key_Backspace:
            if (!m_points.empty()) {
                m_points.pop_back();
                m_willClose = false;
                updatePreview();
            }
            break;
        case Qt::Key_Escape:
            if (!m_points.empty()) {
                reset();
            } else {
                m_doc->setEditMode(TikzEditMode::ModeSelect); // deletes this
            }
            break;
        default:
            event->ignore();
            break;
    }
}

void DrawPathTool::finish(bool closed)
{
    // a path needs at least one line
    if (m_points.size() < 2) {
        return;
    }

    tikz::core::PathData data(m_doc);
    data.start = m_points.front();
    for (size_t i = 1; i < m_points.size(); ++i) {
        data.segments.push_back(tikz::core::LineSegment{m_points[i]});
    }
    data.closed = closed;

    // Do not access any member from now on: changing the mode deletes this tool.
    DocumentPrivate * doc = m_doc;
    doc->setEditMode(TikzEditMode::ModeSelect);

    PathItem * item = nullptr;
    {
        tikz::core::Transaction transaction(doc, QStringLiteral("Create Path"));
        item = doc->createPathItem();
        item->path()->setData(data);
    }
    item->setSelected(true);
}

}
}

// kate: indent-width 4; replace-tabs on;
