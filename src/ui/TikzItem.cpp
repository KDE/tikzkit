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

#include "TikzItem.h"
#include "MouseEvent.h"
#include "QuickShapes.h"
#include "TikzScene.h"

#include <QKeyEvent>
#include <QTransform>

using namespace tikz::ui;

TikzItem::TikzItem(qreal zValue)
    : QObject()
    , m_zValue(zValue)
{
}

TikzItem::~TikzItem()
{
    if (m_scene) {
        m_scene->removeItem(this);
    }
}

TikzScene * TikzItem::scene() const
{
    return m_scene;
}

QPointF TikzItem::pos() const
{
    return m_pos;
}

qreal TikzItem::rotation() const
{
    return m_rotation;
}

qreal TikzItem::zValue() const
{
    return m_zValue;
}

bool TikzItem::hasFixedSize() const
{
    return false;
}

const DrawShapes & TikzItem::shapes() const
{
    return m_shapes;
}

QVariantList TikzItem::quickShapes() const
{
    return tikz::ui::quickShapes(m_shapes);
}

bool TikzItem::contains(const QPointF & point) const
{
    Q_UNUSED(point)
    return false;
}

QPointF TikzItem::mapToScene(const QPointF & point) const
{
    return m_pos + QTransform().rotate(m_rotation).map(point);
}

QPointF TikzItem::mapFromScene(const QPointF & scenePos, const QPointF & pixelsPerPoint) const
{
    QPointF point = scenePos - m_pos;
    if (hasFixedSize()) {
        point = QPointF(point.x() * pixelsPerPoint.x(), point.y() * pixelsPerPoint.y());
    }
    return QTransform().rotate(-m_rotation).map(point);
}

void TikzItem::setPos(const QPointF & pos)
{
    if (m_pos != pos) {
        m_pos = pos;
        Q_EMIT geometryChanged();
    }
}

void TikzItem::setRotation(qreal rotation)
{
    if (m_rotation != rotation) {
        m_rotation = rotation;
        Q_EMIT geometryChanged();
    }
}

bool TikzItem::isSelectable() const
{
    return false;
}

bool TikzItem::isSelected() const
{
    return m_selected;
}

void TikzItem::setSelected(bool selected)
{
    if (m_scene && m_selected != selected) {
        QVector<TikzItem *> items = m_scene->selectedItems();
        if (selected) {
            items.append(this);
        } else {
            items.removeOne(this);
        }
        m_scene->setSelectedItems(items);
    }
}

bool TikzItem::isHovered() const
{
    return m_hovered && !m_selected;
}

void TikzItem::setHovered(bool hovered)
{
    if (m_hovered != hovered) {
        m_hovered = hovered;
        updateShapes();
    }
}

void TikzItem::mousePressEvent(MouseEvent * event)
{
    event->accepted = isSelectable();
    if (isSelectable() && !isSelected() && !(event->modifiers & Qt::ControlModifier)) {
        m_scene->setSelectedItems({this});
    }
}

void TikzItem::mouseMoveEvent(MouseEvent * event)
{
    Q_UNUSED(event)
}

void TikzItem::mouseReleaseEvent(MouseEvent * event)
{
    if (!isSelectable() || m_scene->mousePressPos() != event->scenePos) {
        return;
    }

    if (event->modifiers & Qt::ControlModifier) {
        setSelected(!isSelected());
    } else {
        m_scene->setSelectedItems({this});
    }
}

void TikzItem::mouseDoubleClickEvent(MouseEvent * event)
{
    mousePressEvent(event);
}

void TikzItem::keyPressEvent(QKeyEvent * event)
{
    event->ignore();
}

void TikzItem::contextMenuEvent(MouseEvent * event)
{
    event->accepted = false;
}

void TikzItem::updateShapes()
{
    // drawing is expensive, therefore only emit the signal if required
    const DrawShapes shapes = createShapes();
    if (m_shapes != shapes) {
        m_shapes = shapes;
        Q_EMIT shapesChanged();
    }
}

ShapeItem::ShapeItem(qreal zValue, bool hasFixedSize)
    : TikzItem(zValue)
    , m_hasFixedSize(hasFixedSize)
{
}

void ShapeItem::setShapes(const DrawShapes & shapes)
{
    m_newShapes = shapes;
    updateShapes();
}

bool ShapeItem::hasFixedSize() const
{
    return m_hasFixedSize;
}

DrawShapes ShapeItem::createShapes() const
{
    return m_newShapes;
}

// kate: indent-width 4; replace-tabs on;
