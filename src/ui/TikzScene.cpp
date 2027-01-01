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

#include "TikzScene.h"

#include "DocumentPrivate.h"
#include "MouseEvent.h"
#include "NodeItem.h"
#include "PathItem.h"
#include "ProxyTool.h"
#include "Renderer.h"

#include <tikz/core/Transaction.h>
#include <tikz/core/Value.h>

#include <QKeyEvent>

#include <algorithm>

namespace tikz {
namespace ui {

TikzScene::TikzScene(DocumentPrivate * doc)
    : QAbstractListModel(doc)
    , m_doc(doc)
{
    m_tool = new ProxyTool(doc, this);
}

TikzScene::~TikzScene()
{
    // tools remove their items from the scene
    delete m_tool;
}

DocumentPrivate * TikzScene::document() const
{
    return m_doc;
}

QRectF TikzScene::sceneRect()
{
    return QRectF(-tikz::cm2pt(15), -tikz::cm2pt(15), tikz::cm2pt(30), tikz::cm2pt(30));
}

void TikzScene::addItem(TikzItem * item, TikzItem * above)
{
    Q_ASSERT(!item->m_scene);
    item->m_scene = this;
    item->updateShapes();

    const int index = above ? m_items.indexOf(above) : m_items.size();
    Q_ASSERT(index >= 0);
    beginInsertRows(QModelIndex(), index, index);
    m_items.insert(index, item);
    endInsertRows();
}

void TikzScene::removeItem(TikzItem * item)
{
    const int index = m_items.indexOf(item);
    Q_ASSERT(index >= 0);

    beginRemoveRows(QModelIndex(), index, index);
    m_items.remove(index);
    endRemoveRows();

    item->m_scene = nullptr;
    if (m_hoveredItem == item) {
        m_hoveredItem = nullptr;
    }
    if (m_mouseGrabber == item) {
        m_mouseGrabber = nullptr;
    }
    if (item->m_selected) {
        item->m_selected = false;
        m_selectedItems.removeOne(item);
        Q_EMIT selectionChanged();
    }
}

QVector<TikzItem *> TikzScene::itemsAt(const QPointF & scenePos, const QPointF & pixelsPerPoint) const
{
    QVector<TikzItem *> items;
    for (auto it = m_items.rbegin(); it != m_items.rend(); ++it) {
        if ((*it)->contains((*it)->mapFromScene(scenePos, pixelsPerPoint))) {
            items.append(*it);
        }
    }
    // for the same z value, items with a higher index are on top
    std::stable_sort(items.begin(), items.end(), [](const TikzItem * lhs, const TikzItem * rhs) {
        return lhs->zValue() > rhs->zValue();
    });
    return items;
}

QVector<TikzItem *> TikzScene::selectedItems() const
{
    return m_selectedItems;
}

void TikzScene::setSelectedItems(const QVector<TikzItem *> & items)
{
    if (m_selectedItems == items) {
        return;
    }

    const QVector<TikzItem *> changedItems = m_selectedItems + items;
    m_selectedItems = items;
    for (TikzItem * item : changedItems) {
        item->m_selected = items.contains(item);
        item->updateShapes();
    }
    Q_EMIT selectionChanged();
}

void TikzScene::clearSelection()
{
    setSelectedItems({});
}

void TikzScene::setEditMode(TikzEditMode mode)
{
    if (mode != m_editMode) {
        // new items are created without affecting the selected ones
        if (mode != TikzEditMode::ModeSelect) {
            clearSelection();
        }
        m_editMode = mode;
        Q_EMIT editModeChanged(mode);
    }
}

TikzEditMode TikzScene::editMode() const
{
    return m_editMode;
}

void TikzScene::mousePressEvent(MouseEvent * event)
{
    m_mousePressPos = event->scenePos;
    if (m_tool->grabsEvents()) {
        m_tool->mousePressEvent(event);
        return;
    }

    // the first item that accepts the event also gets all following events
    for (TikzItem * item : itemsAt(event->scenePos, event->view->pixelsPerPoint())) {
        event->accepted = true;
        m_mouseGrabber = item;
        item->mousePressEvent(event);
        if (event->accepted) {
            return;
        }
        m_mouseGrabber = nullptr;
    }

    if (!(event->modifiers & Qt::ControlModifier)) {
        clearSelection();
    }
    m_tool->mousePressEvent(event);
}

void TikzScene::mouseMoveEvent(MouseEvent * event)
{
    if (m_tool->grabsEvents()) {
        m_tool->mouseMoveEvent(event);
    } else if (m_mouseGrabber) {
        m_mouseGrabber->mouseMoveEvent(event);
    } else {
        const auto items = itemsAt(event->scenePos, event->view->pixelsPerPoint());
        setHoveredItem(items.isEmpty() ? nullptr : items.first());
        m_tool->mouseMoveEvent(event);
    }
}

void TikzScene::mouseReleaseEvent(MouseEvent * event)
{
    if (m_tool->grabsEvents()) {
        m_tool->mouseReleaseEvent(event);
    } else if (m_mouseGrabber) {
        TikzItem * item = m_mouseGrabber;
        m_mouseGrabber = nullptr;
        item->mouseReleaseEvent(event);
    } else {
        m_tool->mouseReleaseEvent(event);
    }
}

void TikzScene::mouseDoubleClickEvent(MouseEvent * event)
{
    if (m_tool->grabsEvents()) {
        m_tool->mouseDoubleClickEvent(event);
        return;
    }

    // Qt also sends the second press event of a double click
    if (m_mouseGrabber) {
        mouseReleaseEvent(event);
    }

    for (TikzItem * item : itemsAt(event->scenePos, event->view->pixelsPerPoint())) {
        event->accepted = true;
        m_mouseGrabber = item;
        item->mouseDoubleClickEvent(event);
        if (event->accepted) {
            return;
        }
        m_mouseGrabber = nullptr;
    }
}

void TikzScene::contextMenuEvent(MouseEvent * event)
{
    if (m_tool->grabsEvents() || m_mouseGrabber) {
        return;
    }

    for (TikzItem * item : itemsAt(event->scenePos, event->view->pixelsPerPoint())) {
        event->accepted = true;
        item->contextMenuEvent(event);
        if (event->accepted) {
            return;
        }
    }
    clearSelection();
}

void TikzScene::mouseLeaveEvent()
{
    if (!m_mouseGrabber) {
        setHoveredItem(nullptr);
    }
}

QPointF TikzScene::mousePressPos() const
{
    return m_mousePressPos;
}

void TikzScene::setHoveredItem(TikzItem * item)
{
    if (m_hoveredItem != item) {
        if (m_hoveredItem) {
            m_hoveredItem->setHovered(false);
        }
        m_hoveredItem = item;
        if (m_hoveredItem) {
            m_hoveredItem->setHovered(true);
        }
    }
}

void TikzScene::keyPressEvent(QKeyEvent * event)
{
    if (m_mouseGrabber) {
        m_mouseGrabber->keyPressEvent(event);
        if (event->isAccepted()) {
            return;
        }
        event->accept();
    }

    // pass key event to current tool, if possible
    m_tool->keyPressEvent(event);
    if (event->isAccepted()) {
        return;
    }

    // on Del, remove selected items
    if (event->key() == Qt::Key_Delete && !document()->transactionRunning()) {

        // group deletion of items
        tikz::core::Transaction transaction(m_doc, QStringLiteral("Delete Items"));

        // delete all selected items
        for (TikzItem * item : selectedItems()) {
            if (auto node = qobject_cast<NodeItem *>(item)) {
                m_doc->deleteNodeItem(node);
            } else if (auto path = qobject_cast<PathItem *>(item)) {
                m_doc->deletePathItem(path);
            }
        }
        event->accept();
    }
}

int TikzScene::rowCount(const QModelIndex & parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant TikzScene::data(const QModelIndex & index, int role) const
{
    if (!index.isValid() || role != Qt::UserRole) {
        return QVariant();
    }
    return QVariant::fromValue<QObject *>(m_items[index.row()]);
}

QHash<int, QByteArray> TikzScene::roleNames() const
{
    return {{Qt::UserRole, "item"}};
}

}
}

// kate: indent-width 4; replace-tabs on;
