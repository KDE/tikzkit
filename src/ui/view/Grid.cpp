/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2014 Dominik Haumann <dhaumann@kde.org>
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

#include "Grid.h"
#include "TikzScene.h"

#include <tikz/core/Value.h>
#include <QLineF>
#include <QPainter>
#include <QRectF>
#include <QVarLengthArray>

namespace tikz {
namespace ui {

class GridPrivate
{
public:
    bool dirty = true;
    qreal zoom = 1.0;
    QPointF origin;
    QPointF pixelsPerPoint = QPointF(1, 1);
    QRectF rect;
    tikz::Unit unit = tikz::Unit::Centimeter;

    QVarLengthArray<QLineF, 256> majorLines;
    QVarLengthArray<QLineF, 256> minorLines;
    QVarLengthArray<QLineF, 256> tenthLines;

    /**
     * Returns the number of lines that are visible per unit:
     * -  1 equals only major lines
     * -  2 means each unit is subdivided once
     * - 10 means each unit is subdivided 10 times line
     * The return value is guaranteed to be greater or equal to 1.
     */
    int linesPerUnit() const
    {
        // how much space does one unit have on screen [cm] ?
        const tikz::Value oneUnitOnScreen = tikz::Value(zoom, unit);

        // we want a line each 5 mm
        int lpu = 1;
        while ((oneUnitOnScreen / lpu) >= tikz::Value(10, tikz::Unit::Millimeter)) {
            if (lpu == 1) {
                lpu *= 2;
            } else if (lpu == 2) {
                lpu *= 5;
            } else {
                break;
            }
        }

        Q_ASSERT(lpu > 0);
        return lpu;
    }

    /**
     * Update the cached major and minor lines.
     */
    void updateCache(const QRectF & r)
    {
        if (rect != r || dirty) {
            dirty = false;
            rect = r;

            // we want a line each 5 mm
            const auto lpu = linesPerUnit();
//             qDebug() << "lines per unit" << lpu;

            majorLines.clear();
            minorLines.clear();
            tenthLines.clear();

            const Value one(1, unit);

            tikz::Value left = tikz::Value(tikz::Value(rect.left()).convertTo(unit).value());
            left = tikz::Value(std::floor(left.value()), unit);

            tikz::Value top = tikz::Value(tikz::Value(rect.top()).convertTo(unit).value());
            top = tikz::Value(std::ceil(top.value()), unit);

            //
            // vertical lines
            //
            int i = 0;
            for (tikz::Value x = left; x.toPoint() < rect.right(); x += one) {
                QLineF l(x.toPoint(), rect.top(), x.toPoint(), rect.bottom());
                majorLines.append(l);

                if (lpu >= 2) {
                    auto tx = x + (one / 2);
                    minorLines.append(QLineF(tx.toPoint(), rect.top(), tx.toPoint(), rect.bottom()));
                }

                if (lpu == 10) {
                    const qreal tenth = (one / 10).toPoint();
                    l.translate(tenth, 0);
                    tenthLines.append(l);
                    l.translate(tenth, 0);
                    tenthLines.append(l);
                    l.translate(tenth, 0);
                    tenthLines.append(l);
                    l.translate(tenth, 0);
                    tenthLines.append(l);

                    l.translate(2 * tenth, 0);
                    tenthLines.append(l);
                    l.translate(tenth, 0);
                    tenthLines.append(l);
                    l.translate(tenth, 0);
                    tenthLines.append(l);
                    l.translate(tenth, 0);
                    tenthLines.append(l);
                }
                ++i;
            }

            //
            // horizontal lines
            //
            i = 0;
            for (tikz::Value y = top; y.toPoint() < rect.bottom(); y += one) {
                QLineF l(rect.left(), y.toPoint(), rect.right(), y.toPoint());
                majorLines.append(l);

                if (lpu >= 2) {
                    auto ty = y + (one / 2);
                    minorLines.append(QLineF(rect.left(), ty.toPoint(), rect.right(), ty.toPoint()));
                }

                if (lpu == 10) {
                    const qreal tenth = (one / 10).toPoint();
                    l.translate(0, tenth);
                    tenthLines.append(l);
                    l.translate(0, tenth);
                    tenthLines.append(l);
                    l.translate(0, tenth);
                    tenthLines.append(l);
                    l.translate(0, tenth);
                    tenthLines.append(l);

                    l.translate(0, 2 * tenth);
                    tenthLines.append(l);
                    l.translate(0, tenth);
                    tenthLines.append(l);
                    l.translate(0, tenth);
                    tenthLines.append(l);
                    l.translate(0, tenth);
                    tenthLines.append(l);
                }
                ++i;
            }

        }
    }
};

Grid::Grid(QQuickItem * parent)
    : QQuickPaintedItem(parent)
    , d(new GridPrivate())
{
}

Grid::~Grid()
{
    delete d;
}

void Grid::paint(QPainter * p)
{
    // the y axis of TikZ points upwards
    const auto transform = QTransform(d->pixelsPerPoint.x(), 0, 0, -d->pixelsPerPoint.y(),
                                      d->origin.x(), d->origin.y());
    const QRectF rect = transform.inverted().mapRect(boundingRect()) | TikzScene::sceneRect();
    d->updateCache(rect);

    p->save();
    p->setTransform(transform, true);
    p->setRenderHints(QPainter::Antialiasing, false);

    QPen pen(QColor(230, 230, 230));
    pen.setWidth(0);
    p->setPen(pen);
    p->drawLines(d->majorLines.data(), d->majorLines.size());

    pen.setDashPattern(QVector<qreal>() << 6 << 3);
    p->setPen(pen);
    p->drawLines(d->minorLines.data(), d->minorLines.size());

    pen.setDashPattern(QVector<qreal>() << 1 << 2);
    p->setPen(pen);
    p->drawLines(d->tenthLines.data(), d->tenthLines.size());

    p->restore();
}

void Grid::setUnit(tikz::Unit unit)
{
    if (d->unit != unit) {
        d->unit = unit;
        d->dirty = true;
        update();
    }
}

tikz::Unit Grid::unit() const noexcept
{
    return d->unit;
}

void Grid::setZoom(qreal zoomFactor)
{
    if (d->zoom != zoomFactor) {
        d->zoom = zoomFactor;
        d->dirty = true;
        update();
    }
}

void Grid::setOrigin(const QPointF & origin)
{
    if (d->origin != origin) {
        d->origin = origin;
        update();
    }
}

void Grid::setPixelsPerPoint(const QPointF & pixelsPerPoint)
{
    if (d->pixelsPerPoint != pixelsPerPoint) {
        d->pixelsPerPoint = pixelsPerPoint;
        update();
    }
}

qreal Grid::zoom() const noexcept
{
    return d->zoom;
}

tikz::Value Grid::snapValue(const tikz::Value & value) const
{
    const int lpu = d->linesPerUnit();
    const Value one(1.0 / lpu, d->unit);

    // snap to the grid and return a Value using the Grid's d->unit
    const auto snappedValue = tikz::Value(qRound(value.convertTo(d->unit).value() / one.value()) * one.value(), d->unit);
//     qDebug() << value << "converts to:" << snappedValue;
    return snappedValue;
}

tikz::Pos Grid::snapPos(const tikz::Pos & pos) const
{
    return tikz::Pos(snapValue(pos.x()), snapValue(pos.y()));
}

}
}

// kate: indent-width 4; replace-tabs on;
