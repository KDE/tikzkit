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

#ifndef TIKZ_UI_PATH_ITEM_H
#define TIKZ_UI_PATH_ITEM_H

#include "TikzItem.h"

#include <tikz/core/tikz.h>
#include <tikz/core/Uid.h>

namespace tikz {
namespace core {
    class Path;
    class Style;
}

namespace ui {

class DocumentPrivate;
class PathGeometry;
class PathPrivate;

/**
 * Shows a tikz::core::Path in the scene.
 *
 * This class only connects the path with the scene. The course of the
 * path is computed by PathGeometry, and drawn by PathRenderer.
 */
class TIKZKITUI_EXPORT PathItem :  public TikzItem
{
    Q_OBJECT

    public:
        /**
         * Constructor for @p path.
         */
        explicit PathItem(tikz::core::Path * path);

        /**
         * Destructor
         */
        virtual ~PathItem();

        /**
         * Returns the associated document, if available.
         */
        DocumentPrivate * document() const;

        /**
         * Returns the pointer to the associated Path.
         */
        tikz::core::Path * path() const;

        /**
         * Returns path().uid();
         */
        tikz::core::Uid uid() const;

        /**
         * Get the Style of this path.
         * The returned pointer is always valid.
         */
        tikz::core::Style* style() const;

        /**
         * Returns the current course of the path in scene coordinates.
         */
        const PathGeometry & geometry() const;

    //
    // reimplemented from TikzItem
    //
    public:
        /**
         * Paths can be selected.
         */
        bool isSelectable() const override;

        /**
         * Returns true, if @p point is on or close to the path. If the path is
         * filled, this includes the filled area.
         */
        bool contains(const QPointF & point) const override;

        /**
         * Select the path, and activate the segment at the mouse position.
         */
        void mousePressEvent(MouseEvent * event) override;

        /**
         * Insert a point at the mouse position.
         */
        void mouseDoubleClickEvent(MouseEvent * event) override;

        /**
         * Emit contextMenuRequested().
         */
        void contextMenuEvent(MouseEvent * event) override;

    protected:
        DrawShapes createShapes() const override;

    Q_SIGNALS:
        /**
         * This signal is emitted whenever this path changes in any way.
         * This is the same as the signal path()->changed().
         */
        void changed();

        /**
         * This signal is emitted if the user requests a context menu. The path is
         * selected, and the segment at the mouse position is active, see
         * PathSelection.
         */
        void contextMenuRequested(tikz::ui::MouseEvent * event);

    private Q_SLOTS:
        /**
         * Called when the path, its style or one of its nodes changed.
         */
        void slotUpdate();

    private:
        PathPrivate * const d;
};

}
}

#endif // TIKZ_UI_PATH_ITEM_H

// kate: indent-width 4; replace-tabs on;
