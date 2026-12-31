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

#ifndef TIKZ_UI_RENDERER_H
#define TIKZ_UI_RENDERER_H

#include "tikzui_export.h"

#include <tikz/core/Value.h>
#include <tikz/core/Pos.h>

#include <QAbstractScrollArea>
#include <QPointF>

class QMouseEvent;
class QQuickItem;
class QQuickView;

namespace tikz {
namespace ui {

class DocumentPrivate;
class Ruler;
class Grid;
class ZoomController;

/**
 * Shows the scene of a document with grid, rulers and scroll bars.
 *
 * Everything except for the scroll bars is drawn by a QQuickView, see View.qml. This
 * class computes the position and the scale of the scene, and passes the mouse and key
 * events of the QQuickView to the scene.
 */
class TIKZKITUI_EXPORT Renderer : public QAbstractScrollArea
{
    Q_OBJECT

    public:
        /**
         * Constructor.
         */
        explicit Renderer(DocumentPrivate * document, QWidget * parent = nullptr);

        /**
         * Destructor.
         */
        virtual ~Renderer();

        /**
         * Returns the associated tikz Document.
         */
        DocumentPrivate * document() const;

        /**
         * Returns the window that shows the scene.
         */
        QQuickView * quickView() const;

        /**
         * Snap @p value to the grid.
         */
        tikz::Value snapValue(const tikz::Value & value) const;

        /**
         * Snap x/y components of @p pos to the grid.
         */
        tikz::Pos snapPos(const tikz::Pos & pos) const;

        /**
         * Snap @p angle in degrees to a 15° raster.
         */
        qreal snapAngle(qreal angle) const;

        /**
         * Returns the ZoomController object that handles the zoom operations.
         */
        ZoomController * zoomController() const;

    //
    // coordinates
    //
    public:
        /**
         * Returns the scale of the scene. For a zoom of 100 %, the drawing has its
         * real size on the screen.
         */
        QPointF pixelsPerPoint() const;

        /**
         * Map @p scenePos to the coordinates of quickView().
         */
        QPointF mapFromScene(const QPointF & scenePos) const;

        /**
         * Map @p viewPos in coordinates of quickView() to the scene.
         */
        QPointF mapToScene(const QPointF & viewPos) const;

        /**
         * Scroll such that @p scenePos is in the center, if possible.
         */
        void centerOn(const QPointF & scenePos);

    public Q_SLOTS:
        /**
         * Sets the zoom factor. 1.0 maps to 100%. If the mouse is above the view, the
         * position below the mouse stays the same, otherwise the center.
         */
        void setZoom(qreal zoomFactor);

    Q_SIGNALS:
        /**
         * This signal is emitted whenever the mouse moved on the view.
         */
        void mousePositionChanged(const tikz::Pos & pos);

    protected:
        bool eventFilter(QObject * watched, QEvent * event) override;
        bool event(QEvent * event) override;
        void keyPressEvent(QKeyEvent * event) override;
        void resizeEvent(QResizeEvent * event) override;
        void scrollContentsBy(int dx, int dy) override;

    private:
        void mousePressed(QMouseEvent * event);
        void mouseMoved(QMouseEvent * event);
        void mouseReleased(QMouseEvent * event);
        void showContextMenu(const QPointF & viewPos, const QPoint & globalPos);

        /**
         * Returns the visible part of the scene in the coordinates of quickView().
         */
        QRectF drawingRect() const;

        /**
         * Scroll such that @p scenePos is at the position @p viewPos.
         */
        void scrollTo(const QPointF & scenePos, const QPointF & viewPos);

        /**
         * Update everything after the size of the view or the scale changed.
         */
        void updateView();
        void updateScrollBars();
        void updateQuickItems();

    private:
        DocumentPrivate * m_doc;
        QQuickView * m_quickView;
        QQuickItem * m_drawingArea;
        Grid * m_grid;
        Ruler * m_hRuler;
        Ruler * m_vRuler;
        ZoomController * m_zoomController;

        qreal m_zoom = 1.0;
        // scene position in the center of the view
        QPointF m_center;
        // position of the mouse in quickView()
        QPointF m_mousePos;
        bool m_isMouseInside = false;
        // scroll with the middle mouse button
        bool m_handTool = false;
        QPointF m_handPos;
};

}
}

#endif // TIKZ_UI_RENDERER_H

// kate: indent-width 4; replace-tabs on;
