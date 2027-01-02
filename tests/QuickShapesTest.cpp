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

#include "QuickShapesTest.h"
#include "ImageDiffer.h"

#include <tikz/ui/QuickShapes.h>

#include <QtTest/QTest>
#include <QPainter>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickView>

#include <memory>

QTEST_MAIN(QuickShapesTest)

using namespace tikz::ui;

static constexpr QSize s_size(420, 260);

static DrawShape line(const QPainterPath & path, qreal width, const QVector<qreal> & dashPattern = {})
{
    DrawShape shape;
    shape.path = path;
    shape.strokeColor = Qt::black;
    shape.strokeWidth = width;
    shape.dashPattern = dashPattern;
    return shape;
}

static QPainterPath polyline(const QVector<QPointF> & points)
{
    QPainterPath path;
    path.addPolygon(QPolygonF(points));
    return path;
}

void QuickShapesTest::initTestCase()
{
    if (!qEnvironmentVariableIsSet("QSG_RHI_BACKEND")) {
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    }
}

void QuickShapesTest::testShapes_data()
{
    QTest::addColumn<DrawShapes>("shapes");

    QPainterPath loop(QPointF(-40, -20));
    loop.cubicTo(80, 40, -80, 40, 40, -20);
    QPainterPath ellipse;
    ellipse.addEllipse(QPointF(0, 0), 40, 22);

    QTest::newRow("line") << DrawShapes{line(polyline({{-40, -20}, {40, 20}}), 0.4)};
    QTest::newRow("rectangle") << DrawShapes{line(polyline({{-40, -20}, {40, -20}, {40, 20}, {-40, 20}, {-40, -20}}), 2)};
    QTest::newRow("curve") << DrawShapes{line(loop, 1.6)};
    QTest::newRow("dashed curve") << DrawShapes{line(loop, 1.6, {2, 2})};

    // the crossing must not be darker
    DrawShape shape = line(loop, 6);
    shape.opacity = 0.4;
    QTest::newRow("transparent curve") << DrawShapes{shape};

    // miters are cut off below 11.5 degree
    QTest::newRow("miter 40 degree") << DrawShapes{line(polyline({{-40, -29}, {40, 0}, {-40, 29}}), 3)};
    QTest::newRow("miter 20 degree") << DrawShapes{line(polyline({{-40, -14}, {40, 0}, {-40, 14}}), 3)};
    QTest::newRow("miter 10 degree") << DrawShapes{line(polyline({{-40, -7}, {40, 0}, {-40, 7}}), 3)};
    // the corner between the last and the first line
    QTest::newRow("miter closed") << DrawShapes{line(polyline({{40, 0}, {-40, 7}, {-40, -7}, {40, 0}}), 3)};

    shape = line(polyline({{-40, -15}, {0, 15}, {40, -15}}), 6);
    shape.capStyle = Qt::RoundCap;
    shape.joinStyle = Qt::RoundJoin;
    QTest::newRow("round") << DrawShapes{shape};

    shape = line(polyline({{-40, -15}, {0, 15}, {40, -15}}), 3);
    shape.cosmetic = true;
    QTest::newRow("cosmetic") << DrawShapes{shape};

    shape = DrawShape();
    shape.path = ellipse;
    shape.fillColor = QColor(200, 100, 30);
    QTest::newRow("filled ellipse") << DrawShapes{shape};
    QTest::newRow("filled ellipse with line") << DrawShapes{shape, line(ellipse, 1.2)};
    shape.strokeColor = Qt::blue;
    shape.strokeWidth = 4;
    shape.opacity = 0.5;
    QTest::newRow("transparent ellipse with line") << DrawShapes{shape};
}

void QuickShapesTest::testShapes()
{
    QFETCH(DrawShapes, shapes);

    // 1.4 is the factor for 100 dpi, 7 for a zoom of 500 %
    for (const qreal scale : {1.4, 4.0, 7.0}) {
        QQuickView view;
        QQmlComponent component(view.engine());
        component.setData("import QtQuick; import 'qrc:/qml'\n"
                          "Item {\n"
                          "    property real factor; property var shapes\n"
                          "    x: 210; y: 130\n"
                          "    transform: Scale { xScale: factor; yScale: -factor }\n"
                          "    DrawShapes { scaleFactor: factor; model: shapes }\n"
                          "}", QUrl());
        std::unique_ptr<QObject> item(component.createWithInitialProperties(
            {{"factor", scale}, {"shapes", quickShapes(shapes)}}));
        QVERIFY2(item, qPrintable(component.errorString()));
        qobject_cast<QQuickItem *>(item.get())->setParentItem(view.contentItem());
        view.resize(s_size);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));

        QImage image = view.grabWindow().convertToFormat(QImage::Format_RGB32);
        QImage reference(image.size(), QImage::Format_RGB32);
        reference.fill(Qt::white);
        QPainter painter(&reference);
        // Scale the shapes instead of the painter, since QPainter calculates the
        // outline of curves before scaling, which is not precise enough.
        const qreal ratio = view.devicePixelRatio();
        painter.translate(210 * ratio, 130 * ratio);
        DrawShapes scaledShapes = shapes;
        for (DrawShape & shape : scaledShapes) {
            shape.path = QTransform::fromScale(scale * ratio, -scale * ratio).map(shape.path);
            shape.strokeWidth *= shape.cosmetic ? ratio : scale * ratio;
        }
        paintShapes(&painter, scaledShapes);
        painter.end();

        image.setText("Origin", "210 130");
        reference.setText("Origin", "210 130");
        image.setDevicePixelRatio(1);
        // Only allow differences in the anti-aliasing. Graphics cards draw thin lines
        // a bit darker.
        const bool isSoftware = view.rendererInterface()->graphicsApi() == QSGRendererInterface::Software;
        ImageDiffer differ(1, isSoftware ? 64 : 128, isSoftware ? 0 : 10);
        QVERIFY2(differ.compare(image, reference), qPrintable(QString("scale %1: %2").arg(scale).arg(differ.errorString())));
    }
}

// kate: indent-width 4; replace-tabs on;
