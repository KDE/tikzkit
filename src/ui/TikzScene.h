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

#ifndef TIKZ_UI_TIKZ_SCENE_H
#define TIKZ_UI_TIKZ_SCENE_H

#include "tikzui_export.h"
#include "tikzui.h"

#include <QAbstractListModel>
#include <QPointF>
#include <QRectF>
#include <QVector>

class QKeyEvent;
class TikzItem;

namespace tikz {
namespace ui {

class AbstractTool;
class DocumentPrivate;
struct MouseEvent;

/**
 * The scene contains all items of a document, and passes mouse and key events to the
 * items and to the current tool.
 *
 * All coordinates are in pt, and the y axis points upwards as in TikZ. The scene is a
 * list model with the role "item", which is used by DrawingArea.qml to draw the items.
 */
class TIKZKITUI_EXPORT TikzScene : public QAbstractListModel
{
    Q_OBJECT

    public:
        /**
         * Constructor for the scene of @p document.
         */
        explicit TikzScene(DocumentPrivate * document);

        /**
         * Destructor
         */
        virtual ~TikzScene();

        /**
         * Associated tikz Document.
         */
        DocumentPrivate * document() const;

        /**
         * Returns the area that can be reached with the scroll bars.
         * The point (0, 0) is in the center.
         */
        static QRectF sceneRect();

    //
    // items
    //
    public:
        /**
         * Add @p item to the scene. The scene does not take ownership.
         * For the same z value, @p item is drawn directly below the item @p above,
         * or on top of all items, if @p above is a nullptr.
         */
        void addItem(TikzItem * item, TikzItem * above = nullptr);

        /**
         * Remove @p item from the scene. This also happens if the item is deleted.
         */
        void removeItem(TikzItem * item);

        /**
         * Returns all items at @p scenePos, starting with the topmost one.
         * See also TikzItem::mapFromScene().
         */
        QVector<TikzItem *> itemsAt(const QPointF & scenePos, const QPointF & pixelsPerPoint) const;

    //
    // selection
    //
    public:
        /**
         * Returns all selected items.
         */
        QVector<TikzItem *> selectedItems() const;

        /**
         * Select @p items, and unselect all others.
         */
        void setSelectedItems(const QVector<TikzItem *> & items);

        /**
         * Unselect all items.
         */
        void clearSelection();

    Q_SIGNALS:
        /**
         * This signal is emitted whenever the selection changed.
         */
        void selectionChanged();

    //
    // Edit mode
    //
    public Q_SLOTS:
        /**
         * Set the edit mode to @p mode.
         */
        void setEditMode(TikzEditMode mode);

    public:
        /**
         * Get the current edit mode.
         */
        TikzEditMode editMode() const;

    Q_SIGNALS:
        /**
         * This signal is emitted whenever the edit mode changed.
         */
        void editModeChanged(TikzEditMode mode) const;

    //
    // events, called by the Renderer
    //
    public:
        void mousePressEvent(MouseEvent * event);
        void mouseMoveEvent(MouseEvent * event);
        void mouseReleaseEvent(MouseEvent * event);
        void mouseDoubleClickEvent(MouseEvent * event);
        void contextMenuEvent(MouseEvent * event);
        void keyPressEvent(QKeyEvent * event);

        /**
         * The mouse is not above the scene anymore.
         */
        void mouseLeaveEvent();

        /**
         * Returns the position at which the mouse button was pressed.
         */
        QPointF mousePressPos() const;

    //
    // reimplemented from QAbstractListModel
    //
    public:
        int rowCount(const QModelIndex & parent = QModelIndex()) const override;
        QVariant data(const QModelIndex & index, int role) const override;
        QHash<int, QByteArray> roleNames() const override;

    private:
        void setHoveredItem(TikzItem * item);

    private:
        DocumentPrivate * m_doc;
        TikzEditMode m_editMode = TikzEditMode::ModeSelect;
        AbstractTool * m_tool = nullptr;

        QVector<TikzItem *> m_items;
        QVector<TikzItem *> m_selectedItems;
        TikzItem * m_hoveredItem = nullptr;

        // gets all mouse events until the mouse button is released
        TikzItem * m_mouseGrabber = nullptr;
        QPointF m_mousePressPos;
};

}
}

#endif // TIKZ_UI_TIKZ_SCENE_H

// kate: indent-width 4; replace-tabs on;
