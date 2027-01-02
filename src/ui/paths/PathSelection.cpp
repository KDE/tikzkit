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

#include "PathSelection.h"
#include "DocumentPrivate.h"
#include "PathOperations.h"

#include <tikz/core/Path.h>
#include <tikz/core/Transaction.h>

namespace tikz {
namespace ui {

using namespace tikz::core;

PathSelection::PathSelection(DocumentPrivate * document)
    : QObject(document)
    , m_document(document)
{
    // the path may be changed or deleted, e.g. by undo and redo
    connect(document, &ConfigObject::changed, this, [this]() {
        update(m_uid, m_segment, m_point);
    });
}

Path * PathSelection::path() const
{
    return m_uid.isValid() ? qobject_cast<Path *>(m_document->entity(m_uid)) : nullptr;
}

void PathSelection::setPath(const Uid & uid)
{
    if (m_uid != uid) {
        update(uid, 0, -1);
    }
}

int PathSelection::activeSegment() const
{
    return m_segment;
}

void PathSelection::setActiveSegment(int index)
{
    update(m_uid, index, -1);
}

int PathSelection::activePoint() const
{
    return m_point;
}

void PathSelection::setActivePoint(int index)
{
    const bool isStart = m_segment == index;
    update(m_uid, isStart || index < 1 ? m_segment : index - 1, index);
}

void PathSelection::convertSegment(tikz::SegmentType type)
{
    if (m_segment >= 0) {
        const PathData data = path()->data();
        const PathGeometry geometry(data, m_document->nodeBorderFunction());
        Transaction transaction(m_document, "Change Segment Type");
        path()->setData(PathOperations::convertSegment(data, geometry, m_segment, type));
    }
}

void PathSelection::insertPoint(const QPointF & pos)
{
    if (m_segment >= 0) {
        const int point = m_segment + 1;
        const PathData data = path()->data();
        const PathGeometry geometry(data, m_document->nodeBorderFunction());
        {
            Transaction transaction(m_document, "Insert Point");
            path()->setData(PathOperations::insertPoint(data, geometry, m_segment, pos));
        }
        setActivePoint(point);
    }
}

void PathSelection::movePoint(const MetaPos & pos)
{
    if (m_point >= 0) {
        PathData data = path()->data();
        data.setPoint(m_point, pos);
        Transaction transaction(m_document, "Move Point");
        path()->setData(data);
    }
}

bool PathSelection::canRemovePoint() const
{
    return m_point >= 0 && path()->data().segments.size() > 1;
}

void PathSelection::removePoint()
{
    if (canRemovePoint()) {
        const int point = qMax(0, m_point - 1);
        {
            Transaction transaction(m_document, "Delete Point");
            path()->setData(PathOperations::removePoint(path()->data(), m_point));
        }
        setActivePoint(point);
    }
}

void PathSelection::setClosed(bool closed)
{
    if (path() && path()->data().closed != closed) {
        PathData data = path()->data();
        data.closed = closed;
        Transaction transaction(m_document, closed ? "Close Path" : "Open Path");
        path()->setData(data);
    }
}

void PathSelection::update(const Uid & uid, int segment, int point)
{
    const Uid oldUid = m_uid;
    m_uid = uid;
    const Path * selectedPath = path();
    if (selectedPath) {
        const auto & data = selectedPath->data();
        const int segmentCount = static_cast<int>(data.segments.size()) + (data.closed ? 1 : 0);
        segment = qBound(segmentCount > 0 ? 0 : -1, segment, segmentCount - 1);
        point = point < data.pointCount() ? qMax(-1, point) : -1;
    } else {
        m_uid = Uid();
        segment = -1;
        point = -1;
    }

    const bool sameUid = m_uid == oldUid || (!m_uid.isValid() && !oldUid.isValid());
    if (!sameUid || segment != m_segment || point != m_point) {
        m_segment = segment;
        m_point = point;
        Q_EMIT changed();
    }
}

}
}

// kate: indent-width 4; replace-tabs on;
