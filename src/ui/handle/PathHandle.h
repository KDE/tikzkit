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

#ifndef TIKZ_UI_PATH_HANDLE_H
#define TIKZ_UI_PATH_HANDLE_H

#include "Handle.h"

namespace tikz {
namespace ui {

/**
 * Handle to change a point of a path.
 */
class PathHandle : public Handle
{
    Q_OBJECT

    public:
        /**
         * Meaning of the handle and its index().
         */
        enum Role {
            Point,    ///< point index of the path, see PathData::point()
            Control1, ///< first control point of the segment index
            Control2, ///< second control point of the segment index
            Bend      ///< middle of the segment index, bends lines and curves
        };

    public:
        /**
         * Constructor.
         */
        explicit PathHandle(Role role, int index);

        /**
         * Destructor
         */
        virtual ~PathHandle();

        /**
         * Returns what this handle changes.
         */
        Role role() const;

        /**
         * Returns the index of the point or segment, depending on the role().
         */
        int index() const;

        /**
         * Highlight this handle, if @p current is true.
         */
        void setCurrent(bool current);

    protected:
        /**
         * Draw a square for points of the path, and a circle for all others.
         */
        void paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget = nullptr) override;

    private:
        const Role m_role;
        const int m_index;
        bool m_current = false;
};

}
}

#endif // TIKZ_UI_PATH_HANDLE_H

// kate: indent-width 4; replace-tabs on;
