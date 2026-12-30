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

#ifndef TIKZ_UNDO_SET_PATH_DATA_H
#define TIKZ_UNDO_SET_PATH_DATA_H

#include "UndoItem.h"
#include "PathSegment.h"
#include "Uid.h"

namespace tikz {
namespace core {

/**
 * Changes the start and the segments of a path. This is the only undo item for
 * all changes of the course of a path, e.g. to move, insert or remove points, or
 * to change the type of a segment.
 */
class UndoSetPathData : public UndoItem
{
    public:
        /**
         * Constructor.
         */
        UndoSetPathData(Document * doc);

        /**
         * Constructor. The current data of the path is used for undo.
         */
        UndoSetPathData(const Uid & pathUid, const PathData & newData);

        /**
         * Destructor
         */
        virtual ~UndoSetPathData();

        /**
         * Return uniq undo item id.
         */
        int id() const override {
            return uniqId<decltype(this)>();
        }

        /**
         * Undo: set the old data.
         */
        void undo() override;

        /**
         * Redo: set the new data.
         */
        void redo() override;

        /**
         * Merge undo items, if possible.
         */
        bool mergeWith(const UndoItem * command) override;

    protected:
        /**
        * Load the undo item state from the @p json object.
        */
        void loadData(const QJsonObject & json) override;

        /**
         * Serializie to JSON object.
         */
        QJsonObject saveData() const override;

    private:
        Uid m_pathUid;
        PathData m_undoData;
        PathData m_redoData;
};

}
}

#endif // TIKZ_UNDO_SET_PATH_DATA_H

// kate: indent-width 4; replace-tabs on;
