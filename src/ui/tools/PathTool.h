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

#ifndef TIKZ_UI_PATH_TOOL_H
#define TIKZ_UI_PATH_TOOL_H

#include "AbstractTool.h"

#include <QPointF>
#include <QVector>

#include <memory>

class QGraphicsView;

namespace tikz {
namespace core {
class Transaction;
}
namespace ui {

class AnchorManager;
class Handle;
class PathHandle;
class PathItem;

/**
 * The PathTool allows to modify the points of a path.
 */
class PathTool : public AbstractTool
{
    Q_OBJECT

    public:
        /**
         * Constructor with graphics scene @p scene.
         */
        PathTool(tikz::ui::PathItem * path, QGraphicsScene * scene);

        /**
         * Virtual destructor.
         */
        virtual ~PathTool();

    //
    // AbstractTool overwrites: the handles process all mouse events
    //
    public:
        void mouseMoveEvent(QGraphicsSceneMouseEvent * event) override;
        void mousePressEvent(QGraphicsSceneMouseEvent * event) override;
        void mouseReleaseEvent(QGraphicsSceneMouseEvent * event) override;

    //
    // internal to PathTool
    //
    private Q_SLOTS:
        /**
         * Create one handle per point, if required, and update their positions.
         */
        void updateHandles();

        /**
         * This slot is called whenever a handle moved.
         * @param handle the handle that moved
         * @param scenePos the mouse move position in scene coordinates
         * @param view the view that generated this event
         */
        void handleMoved(tikz::ui::Handle * handle, const QPointF & scenePos, QGraphicsView * view);

        /**
         * This slot is called whenever a handle was pressed with the mouse.
         */
        void handleMousePressed(tikz::ui::Handle * handle, const QPointF & scenePos, QGraphicsView * view);

        /**
         * This slot is called whenever a handle was released with the mouse.
         */
        void handleMouseReleased(tikz::ui::Handle * handle, const QPointF & scenePos, QGraphicsView * view);

    private:
        tikz::ui::PathItem * m_path;
        QVector<PathHandle *> m_handles;
        AnchorManager * m_anchorManager;
        std::unique_ptr<tikz::core::Transaction> m_transaction;
};

}
}

#endif // TIKZ_UI_PATH_TOOL_H

// kate: indent-width 4; replace-tabs on;
