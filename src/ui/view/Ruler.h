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

#ifndef TIKZ_UI_RULER_H
#define TIKZ_UI_RULER_H

#include <tikz/core/tikz.h>

#include <QQuickPaintedItem>

namespace tikz {
namespace ui {

/**
 * Ruler of the Renderer at the top or at the left. Marks the position of the mouse.
 */
class Ruler : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(Qt::Orientation orientation MEMBER m_orientation)

public:
    /**
     * Constructor.
     */
    explicit Ruler(QQuickItem * parent = nullptr);

    /**
     * Draw the ruler.
     */
    void paint(QPainter * painter) override;

public Q_SLOTS:
    /**
     * Set the position of the scene coordinate 0 in pixels.
     */
    void setOrigin(qreal origin);

    /**
     * Set the unit of the numbers.
     */
    void setUnit(tikz::Unit unit);

    /**
     * Set the scale of the scene, see Renderer::pixelsPerPoint().
     */
    void setPixelsPerPoint(qreal pixelsPerPoint);

    /**
     * Set the position of the mouse in pixels.
     */
    void setMousePos(qreal mousePos);

private:
    /**
     * Draw indicator for the current mouse position.
     */
    void drawMouseTick(QPainter * painter);

private:
    Qt::Orientation m_orientation = Qt::Horizontal;
    qreal m_origin = 0.0;
    tikz::Unit m_unit = tikz::Unit::Centimeter;
    qreal m_pixelsPerPoint = 1.0;
    qreal m_mousePos = 0.0;
};

}
}

#endif // TIKZ_UI_RULER_H

// kate: indent-width 4; replace-tabs on;
