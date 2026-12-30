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

#ifndef TIKZ_UI_DRAW_PATH_TOOL_H
#define TIKZ_UI_DRAW_PATH_TOOL_H

#include "AbstractTool.h"

#include <tikz/core/PathSegment.h>

#include <memory>

namespace tikz {
namespace ui {

class AnchorManager;
class DocumentPrivate;
class PathPreviewItem;

/**
 * Tool to draw a new path that consists of straight lines.
 *
 * - click: add a point. A click on a node or one of its anchors attaches it.
 * - click on the first point: close the path and finish
 * - Enter or double click: finish
 * - Backspace: remove the last point
 * - Escape: cancel the path. If there is none, stop drawing.
 *
 * Until the path is finished, only a preview is shown. Therefore, a new path is
 * exactly one undo step. Afterwards, the path is selected to edit it.
 */
class DrawPathTool : public AbstractTool
{
    Q_OBJECT

    public:
        /**
         * Constructor with graphics scene @p scene.
         */
        DrawPathTool(DocumentPrivate * doc, QGraphicsScene * scene);

        /**
         * Virtual destructor.
         */
        virtual ~DrawPathTool();

    //
    // AbstractTool overwrites
    //
    public:
        bool grabsEvents() const override;
        void mouseMoveEvent(QGraphicsSceneMouseEvent * event) override;
        void mousePressEvent(QGraphicsSceneMouseEvent * event) override;
        void mouseReleaseEvent(QGraphicsSceneMouseEvent * event) override;
        void mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event) override;
        void keyPressEvent(QKeyEvent * event) override;

    private:
        /**
         * Discard the current path, e.g. since the nodes in the document changed.
         */
        void reset();

        /**
         * Create the path.
         * @warning This leaves the draw mode, which deletes this tool.
         */
        void finish(bool closed);

        /**
         * Show the current path including a line to the mouse position.
         */
        void updatePreview();

        /**
         * Returns true, if @p scenePos is close to the first point.
         */
        bool isAtStart(const QPointF & scenePos, QGraphicsView * view) const;

    private:
        DocumentPrivate * m_doc;
        AnchorManager * m_anchorManager;
        std::unique_ptr<PathPreviewItem> m_preview;

        // points drawn so far
        std::vector<tikz::core::MetaPos> m_points;
        tikz::core::MetaPos m_mousePos;
        bool m_willClose = false;
};

}
}

#endif // TIKZ_UI_DRAW_PATH_TOOL_H

// kate: indent-width 4; replace-tabs on;
