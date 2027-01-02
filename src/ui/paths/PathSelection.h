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

#ifndef TIKZ_UI_PATH_SELECTION_H
#define TIKZ_UI_PATH_SELECTION_H

#include "tikzui_export.h"

#include <tikz/core/Uid.h>

#include <QObject>

namespace tikz {
namespace core {
class MetaPos;
class Path;
}

namespace ui {

class DocumentPrivate;

/**
 * The PathSelection knows which segment and which point of the selected path are
 * edited by the user.
 *
 * This is a state of the view and therefore not part of the undo history. The
 * indexes always are valid, also if undo and redo change or delete the path.
 */
class TIKZKITUI_EXPORT PathSelection : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int activeSegment READ activeSegment WRITE setActiveSegment NOTIFY changed)
    Q_PROPERTY(int activePoint READ activePoint WRITE setActivePoint NOTIFY changed)

public:
    /**
     * Constructor.
     */
    explicit PathSelection(DocumentPrivate * document);

    /**
     * Returns the selected path. The return value is null, if none or several
     * items are selected.
     */
    tikz::core::Path * path() const;

    /**
     * Select the path @p uid, or no path if @p uid is invalid. If the path
     * changes, the first segment becomes active.
     */
    void setPath(const tikz::core::Uid & uid);

    /**
     * Returns the active segment, or -1. The line that closes a path is the
     * last segment, see PathGeometry::segments().
     */
    int activeSegment() const;

    /**
     * Set the active segment to @p index. No point is active afterwards.
     */
    void setActiveSegment(int index);

    /**
     * Returns the active point, or -1 if there is none.
     */
    int activePoint() const;

    /**
     * Set the active point to @p index. The segment that ends at this point also
     * becomes active, unless the active segment starts there.
     */
    void setActivePoint(int index);

    /**
     * Convert the active segment to @p type as one undo step.
     */
    void convertSegment(tikz::SegmentType type);

    /**
     * Insert a point into the active segment close to @p pos.
     */
    void insertPoint(const QPointF & pos);

    /**
     * Move the active point to @p pos, which may also be a node.
     */
    void movePoint(const tikz::core::MetaPos & pos);

    /**
     * Returns true, if there is an active point and the path has a point left
     * after removing it.
     */
    bool canRemovePoint() const;

    /**
     * Remove the active point. The previous point becomes active.
     */
    void removePoint();

    /**
     * Connect the end with the start, or remove this connection.
     */
    void setClosed(bool closed);

Q_SIGNALS:
    /**
     * This signal is emitted whenever the path, segment or point changes.
     */
    void changed();

private:
    void update(const tikz::core::Uid & uid, int segment, int point);

private:
    DocumentPrivate * m_document;
    tikz::core::Uid m_uid;
    int m_segment = -1;
    int m_point = -1;
};

}
}

#endif // TIKZ_UI_PATH_SELECTION_H

// kate: indent-width 4; replace-tabs on;
