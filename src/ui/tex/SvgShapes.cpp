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

#include "SvgShapes.h"

#include <QPaintDevice>
#include <QPaintEngine>
#include <QPainter>
#include <QSvgRenderer>

#include <cmath>

namespace tex {

/**
 * Instead of painting, this paint engine collects everything as DrawShape%s.
 */
class ShapeEngine : public QPaintEngine
{
public:
    ShapeEngine()
        : QPaintEngine(QPaintEngine::AllFeatures)
    {
    }

    bool begin(QPaintDevice *) override { return true; }
    bool end() override { return true; }
    Type type() const override { return QPaintEngine::User; }
    void updateState(const QPaintEngineState &) override {}

    void drawPath(const QPainterPath & path) override
    {
        const QTransform transform = state->transform();
        const QBrush brush = state->brush();
        const QPen pen = state->pen();
        // without a line, QSvgRenderer uses a pen that does not have a brush
        const bool hasLine = pen.style() != Qt::NoPen && pen.brush().style() != Qt::NoBrush;

        tikz::ui::DrawShape shape;
        shape.path = transform.map(path);
        shape.path.setFillRule(path.fillRule());
        shape.opacity = state->opacity();
        if (brush.style() != Qt::NoBrush) {
            shape.fillColor = brush.color();
        }
        if (hasLine) {
            shape.strokeColor = pen.color();
            shape.strokeWidth = pen.widthF() * std::sqrt(std::abs(transform.determinant()));
            shape.capStyle = pen.capStyle();
            shape.joinStyle = pen.joinStyle();
            if (pen.style() != Qt::SolidLine) {
                shape.dashPattern = pen.dashPattern();
            }
        }

        // all letters usually have the same color: a single shape is much faster
        if (!shapes.isEmpty() && !hasLine) {
            tikz::ui::DrawShape & last = shapes.last();
            const QPainterPath lastPath = last.path;
            last.path = shape.path;
            const bool isSame = last == shape;
            last.path = lastPath;
            if (isSame) {
                last.path.addPath(shape.path);
                return;
            }
        }
        shapes.append(shape);
    }

    void drawPolygon(const QPointF * points, int pointCount, PolygonDrawMode mode) override
    {
        QPainterPath path;
        path.addPolygon(QPolygonF(QVector<QPointF>(points, points + pointCount)));
        if (mode != PolylineMode) {
            path.closeSubpath();
        }
        path.setFillRule(mode == WindingMode ? Qt::WindingFill : Qt::OddEvenFill);
        drawPath(path);
    }

    void drawPixmap(const QRectF &, const QPixmap &, const QRectF &) override {}

    tikz::ui::DrawShapes shapes;
};

class ShapeDevice : public QPaintDevice
{
public:
    QPaintEngine * paintEngine() const override { return &m_engine; }
    const tikz::ui::DrawShapes & shapes() const { return m_engine.shapes; }

protected:
    int metric(PaintDeviceMetric metric) const override
    {
        // the size does not matter, but it must not be empty
        switch (metric) {
            case PdmWidth:
            case PdmHeight: return 10000;
            case PdmDevicePixelRatioScaled: return devicePixelRatioFScale();
            case PdmDevicePixelRatio:
            case PdmNumColors: return 1;
            case PdmDepth: return 32;
            default: return 96;
        }
    }

private:
    mutable ShapeEngine m_engine;
};

tikz::ui::DrawShapes svgShapes(QSvgRenderer * renderer)
{
    ShapeDevice device;
    QPainter painter(&device);
    renderer->render(&painter, renderer->viewBoxF());
    painter.end();
    return device.shapes();
}

}

// kate: indent-width 4; replace-tabs on;
