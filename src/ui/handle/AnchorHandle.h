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

#ifndef TIKZ_UI_ANCHOR_HANDLE_H
#define TIKZ_UI_ANCHOR_HANDLE_H

#include "Handle.h"
#include "NodeItem.h"
#include <tikz/core/MetaPos.h>

#include <QPointer>

namespace tikz {
namespace ui {

/**
 * Marks an anchor of a node. Without anchor, the handle is invisible and covers the
 * entire node.
 */
class AnchorHandle : public Handle
{
    Q_OBJECT

    public:
        /**
         * Constructor.
         */
        AnchorHandle(NodeItem * node, const QString & anchor);

    //
    // node/anchor accessors
    //
    public:
        /**
         * Get the anchor of this anchor handle.
         */
        QString anchor() const;

        /**
         * Get the tikz::core::Node and anchor as MetaPos.
         */
        const tikz::core::MetaPos & metaPos() const;

    //
    // reimplemented from Handle
    //
    public:
        bool hasFixedSize() const override;
        bool contains(const QPointF & point) const override;

    protected:
        DrawShapes createShapes() const override;

    //
    // internal
    //
    private:
        /**
         * The position with anchor of the node.
         */
        tikz::core::MetaPos m_metaPos;

        /**
         * The associated NodeItem.
         */
        QPointer<NodeItem> m_node;
};

}
}

#endif // TIKZ_UI_ANCHOR_HANDLE_H

// kate: indent-width 4; replace-tabs on;
