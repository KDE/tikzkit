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

#ifndef TIKZ_UI_SEGMENT_PROPERTIES_H
#define TIKZ_UI_SEGMENT_PROPERTIES_H

#include "tikzui_export.h"

#include <tikz/core/tikz.h>

#include <QObject>

namespace tikz {
namespace core {
struct PathData;
}

namespace ui {

class PathSelection;

/**
 * Gives access to the active segment of a path by properties. They are described
 * in data/properties.json like all other properties.
 *
 * All properties always exist, since a list of properties should not change while
 * editing. Use isUsed() to find out, whether a property has an effect.
 */
class TIKZKITUI_EXPORT SegmentProperties : public QObject
{
    Q_OBJECT
    Q_PROPERTY(tikz::SegmentType segmentType READ segmentType WRITE setSegmentType)
    Q_PROPERTY(qreal bendAngle READ bendAngle WRITE setBendAngle)
    Q_PROPERTY(qreal outAngle READ outAngle WRITE setOutAngle)
    Q_PROPERTY(qreal inAngle READ inAngle WRITE setInAngle)
    Q_PROPERTY(qreal looseness READ looseness WRITE setLooseness)
    Q_PROPERTY(bool closed READ isClosed WRITE setClosed)

public:
    /**
     * Constructor.
     */
    explicit SegmentProperties(PathSelection * selection, QObject * parent = nullptr);

    /**
     * Returns the names of all properties in the order to display them.
     */
    static QStringList names();

    /**
     * Returns true, if the type of the active segment has the property @p name.
     */
    Q_INVOKABLE bool isUsed(const QString & name) const;

    tikz::SegmentType segmentType() const;
    void setSegmentType(tikz::SegmentType type);

    qreal bendAngle() const;
    void setBendAngle(qreal angle);

    qreal outAngle() const;
    void setOutAngle(qreal angle);

    qreal inAngle() const;
    void setInAngle(qreal angle);

    qreal looseness() const;
    void setLooseness(qreal looseness);

    bool isClosed() const;
    void setClosed(bool closed);

private:
    PathSelection * m_selection;
};

}
}

#endif // TIKZ_UI_SEGMENT_PROPERTIES_H

// kate: indent-width 4; replace-tabs on;
