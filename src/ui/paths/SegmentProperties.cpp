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

#include "SegmentProperties.h"
#include "PathSelection.h"

#include <tikz/core/Document.h>
#include <tikz/core/Path.h>
#include <tikz/core/Transaction.h>

namespace tikz {
namespace ui {

using namespace tikz::core;

/**
 * Returns the active segment as @p Segment, or null if it has another type.
 */
template <typename Segment>
static const Segment * activeSegment(const PathSelection * selection)
{
    const Path * path = selection->path();
    const int index = selection->activeSegment();
    if (!path || index < 0 || index >= static_cast<int>(path->data().segments.size())) {
        return nullptr;
    }
    return std::get_if<Segment>(&path->data().segments[index]);
}

/**
 * Set @p member of the active segment to @p value, if it is a @p Segment.
 * The undo step is called @p action.
 */
template <typename Segment>
static void setMember(PathSelection * selection, qreal Segment::* member, qreal value,
                      const QString & action)
{
    if (activeSegment<Segment>(selection)) {
        PathData data = selection->path()->data();
        std::get<Segment>(data.segments[selection->activeSegment()]).*member = value;
        Transaction transaction(selection->path()->document(), action);
        selection->path()->setData(data);
    }
}

SegmentProperties::SegmentProperties(PathSelection * selection, QObject * parent)
    : QObject(parent)
    , m_selection(selection)
{
}

QStringList SegmentProperties::names()
{
    return {"closed", "segmentType", "bendAngle", "outAngle", "inAngle", "looseness"};
}

bool SegmentProperties::isUsed(const QString & name) const
{
    const bool isBend = activeSegment<BendSegment>(m_selection);
    const bool isInOut = activeSegment<InOutSegment>(m_selection);
    if (name == "bendAngle") {
        return isBend;
    } else if (name == "outAngle" || name == "inAngle") {
        return isInOut;
    } else if (name == "looseness") {
        return isBend || isInOut;
    }
    return m_selection->activeSegment() >= 0;
}

tikz::SegmentType SegmentProperties::segmentType() const
{
    const Path * path = m_selection->path();
    const int index = m_selection->activeSegment();
    if (!path || index < 0 || index >= static_cast<int>(path->data().segments.size())) {
        // the line that closes a path
        return tikz::SegmentType::Line;
    }
    return tikz::core::segmentType(path->data().segments[index]);
}

void SegmentProperties::setSegmentType(tikz::SegmentType type)
{
    m_selection->convertSegment(type);
}

qreal SegmentProperties::bendAngle() const
{
    const auto segment = activeSegment<BendSegment>(m_selection);
    return segment ? segment->angle : 0.0;
}

void SegmentProperties::setBendAngle(qreal angle)
{
    setMember(m_selection, &BendSegment::angle, angle, "Change Bend Angle");
}

qreal SegmentProperties::outAngle() const
{
    const auto segment = activeSegment<InOutSegment>(m_selection);
    return segment ? segment->out : 0.0;
}

void SegmentProperties::setOutAngle(qreal angle)
{
    setMember(m_selection, &InOutSegment::out, angle, "Change Out Angle");
}

qreal SegmentProperties::inAngle() const
{
    const auto segment = activeSegment<InOutSegment>(m_selection);
    return segment ? segment->in : 0.0;
}

void SegmentProperties::setInAngle(qreal angle)
{
    setMember(m_selection, &InOutSegment::in, angle, "Change In Angle");
}

qreal SegmentProperties::looseness() const
{
    if (const auto segment = activeSegment<InOutSegment>(m_selection)) {
        return segment->looseness;
    }
    const auto segment = activeSegment<BendSegment>(m_selection);
    return segment ? segment->looseness : 1.0;
}

void SegmentProperties::setLooseness(qreal looseness)
{
    setMember(m_selection, &BendSegment::looseness, looseness, "Change Looseness");
    setMember(m_selection, &InOutSegment::looseness, looseness, "Change Looseness");
}

bool SegmentProperties::isClosed() const
{
    return m_selection->path() && m_selection->path()->data().closed;
}

void SegmentProperties::setClosed(bool closed)
{
    m_selection->setClosed(closed);
}

}
}

// kate: indent-width 4; replace-tabs on;
