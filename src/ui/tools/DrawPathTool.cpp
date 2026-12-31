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
#include "PathItem.h"
#include "PathRenderer.h"
#include "TikzScene.h"

#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/Transaction.h>

#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QPainter>

namespace tikz {
namespace ui {

// distance in pixels to the first point to close the path
static constexpr qreal s_closeDistance = 8.0;

/**
 * Item that shows the path while drawing, and a circle at the start.
 */
class PathPreviewItem : public QGraphicsItem
{
public:
    PathPreviewItem()
    {
        // above all paths and nodes, below the anchors
        setZValue(9.0);
        setAcceptedMouseButtons(Qt::NoButton);
        setOpacity(0.6);
    }

    void setPath(const tikz::core::PathData & data, tikz::core::Style * style,
                 const PathGeometry::BorderFunction & border, bool willClose)
    {
        prepareGeometryChange();
        m_renderer.update(data, style, border);
        m_willClose = willClose;
        update();
    }

    QPointF start() const
    {
        return m_renderer.geometry().pointPos(0);
    }

    QRectF boundingRect() const override
    {
        // the size of the circle does not depend on the zoom, and is at most 10pt
        const QRectF circle(start() - QPointF(10, 10), QSizeF(20, 20));
        return m_renderer.outline(0.0_mm).boundingRect()
            .united(m_renderer.geometry().path().boundingRect()).united(circle);
    }

    void paint(QPainter * painter, const QStyleOptionGraphicsItem *, QWidget *) override
    {
        DrawShapes shapes = m_renderer.shapes();
        for (DrawShape & shape : shapes) {
            shape.opacity *= 0.6;
        }
        paintShapes(painter, shapes);

        const qreal scale = painter->worldTransform().m11();
        const qreal radius = qMin(9.0, (m_willClose ? 6.0 : 3.0) / qMax(0.01, qAbs(scale)));
        painter->setRenderHints(QPainter::Antialiasing);
        QPen pen(Qt::black);
        pen.setCosmetic(true);
        painter->setPen(pen);
        painter->setBrush(m_willClose ? Qt::yellow : Qt::green);
        painter->drawEllipse(start(), radius, radius);
    }

private:
    PathRenderer m_renderer;
    bool m_willClose = false;
};

DrawPathTool::DrawPathTool(DocumentPrivate * doc, QGraphicsScene * scene)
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
        return;
    }

    if (!m_preview) {
        m_preview.reset(new PathPreviewItem());
        scene()->addItem(m_preview.get());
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
    m_preview->setPath(data, m_doc->style(), m_doc->nodeBorderFunction(), m_willClose);
}

bool DrawPathTool::isAtStart(const QPointF & scenePos, QGraphicsView * view) const
{
    // a closed path requires at least three points
    if (m_points.size() < 3) {
        return false;
    }
    const QPointF vector = scenePos - m_preview->start();
    const qreal scale = view ? qAbs(view->transform().m11()) : 1.0;
    return QPointF::dotProduct(vector, vector) * scale * scale <= s_closeDistance * s_closeDistance;
}

void DrawPathTool::mouseMoveEvent(QGraphicsSceneMouseEvent * event)
{
    QGraphicsView * view = viewForEvent(event);
    m_mousePos = m_anchorManager->snappedPos(event->scenePos(), view);
    m_willClose = isAtStart(event->scenePos(), view);
    updatePreview();
}

void DrawPathTool::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }

    QGraphicsView * view = viewForEvent(event);
    if (isAtStart(event->scenePos(), view)) {
        finish(true); // deletes this
        return;
    }

    m_mousePos = m_anchorManager->snappedPos(event->scenePos(), view);
    if (m_points.empty() || m_points.back() != m_mousePos) {
        m_points.push_back(m_mousePos);
    }
    updatePreview();
}

void DrawPathTool::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
    Q_UNUSED(event)
}

void DrawPathTool::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
    // the first click already added the point
    if (event->button() == Qt::LeftButton) {
        finish(false); // deletes this
    }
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
