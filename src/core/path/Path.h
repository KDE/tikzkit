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

#ifndef TIKZ_PATH_H
#define TIKZ_PATH_H

#include <QObject>

#include "Entity.h"
#include "PathSegment.h"
#include "tikz.h"

namespace tikz {
namespace core {

class Document;
class Node;
class Style;
class Visitor;
class PathPrivate;

/**
 * A path consists of a start position and any number of segments, see PathData.
 * The style including the arrow tips belongs to the entire path, as in TikZ.
 */
class TIKZKITCORE_EXPORT Path : public Entity
{
    Q_OBJECT
    Q_PROPERTY(Uid style READ styleUid)

    public:
        /**
         * Virtual destructor.
         */
        virtual ~Path();

        /**
         * Returns EntityType::Edge.
         */
        tikz::EntityType entityType() const override;

    //
    // visitor pattern
    //
    public:
        /**
         * Visitor pattern.
         * Visits all elements of the document.
         */
        bool accept(Visitor & visitor);

    //
    // internal: changes without an undo step and serialization
    //
    protected:
        /**
         * Set the property @p name to @p value without an undo step.
         */
        void applyProperty(const QString & name, const QVariant & value) override;

        /**
         * Load the state from the @p json object.
         */
        void loadData(const QJsonObject & json) override;

        /**
         * Save the state to the json object.
         */
        QJsonObject saveData() const override;

    //
    // path properties
    //
    public:
        /**
         * Get the Style object of this path.
         * The returned style is always a valid pointer.
         */
        Style * style() const;

        /**
         * Get the Style object of this node.
         * The returned style is always a valid pointer.
         */
        Uid styleUid() const;

        /**
         * Returns the course of this path: its start and all segments.
         */
        const PathData & data() const;

        /**
         * Set the course of this path to @p data.
         * All changes in one Transaction are merged to a single undo item.
         *
         * The path emits changed() also if one of the nodes in @p data changes.
         */
        void setData(const PathData & data);

    //
    // internal to tikz::Document
    //
    protected:
        friend class Document;

        /**
         * Constructor that associates this path with the tikz Document
         * referred to by @p uid.
         * @param uid unique id of the path
         */
        Path(const Uid & uid);

        /**
         * Set the style of this path to @p styleUid. Only called once by
         * Document::createPath(), since each path owns its style.
         */
        void setStyle(const Uid & styleUid);

        /**
         * This function is called for all paths to notify that @p node is
         * about to be deleted. All points attached to @p node keep their
         * position, but do not refer to the node anymore.
         */
        void detachFromNode(Node * node);

    //
    // internal
    //
    private:
        friend class UndoSetPathData;

        /**
         * Private default constructor, not implemented
         */
        Path();

        /**
         * Set the course to @p data without creating an undo item.
         */
        void applyData(const PathData & data);

        /**
         * Set the style to @p styleUid without an undo step.
         */
        void applyStyle(const Uid & styleUid);

    private:
        PathPrivate * const d;
};

}
}

#endif // TIKZ_PATH_H

// kate: indent-width 4; replace-tabs on;
