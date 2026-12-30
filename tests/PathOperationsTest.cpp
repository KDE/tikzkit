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

#include "PathOperationsTest.h"
#include "ShapeParser.h"

#include <tikz/core/Path.h>
#include <tikz/core/PropertyManager.h>
#include <tikz/ui/Document.h>
#include <tikz/ui/PathGeometry.h>
#include <tikz/ui/PathItem.h>
#include <tikz/ui/PathOperations.h>

#include <QtTest/QTest>
#include <QDir>
#include <QTemporaryDir>

QTEST_MAIN(PathOperationsTest)

using namespace tikz::core;
using namespace tikz::ui;

Q_DECLARE_METATYPE(tikz::SegmentType)

static std::unique_ptr<tikz::ui::Document> createDocument(const QString & path)
{
    QTemporaryDir dir;
    QFile file(dir.filePath("path.tkz"));
    if (!file.open(QIODevice::WriteOnly)) {
        return nullptr;
    }
    file.write(QString("node a\n pos = (1cm, 2cm)\n minimumWidth = 1cm\n minimumHeight = 1cm\npath %1\n").arg(path).toUtf8());
    file.close();

    ShapeParser parser;
    auto doc = parser.parse(file.fileName());
    if (!doc) {
        qWarning() << parser.errorString();
    }
    return doc;
}

/**
 * Returns the largest distance in pt of any point on @p lhs to @p rhs.
 */
static qreal maximumDistance(const QPainterPath & lhs, const QPainterPath & rhs)
{
    std::vector<QPointF> points;
    for (int k = 0; k <= 5000; ++k) {
        points.push_back(rhs.pointAtPercent(k / 5000.0));
    }

    qreal result = 0.0;
    for (int i = 0; i <= 50; ++i) {
        const QPointF pos = lhs.pointAtPercent(i / 50.0);
        qreal nearest = 1000.0;
        for (const QPointF & point : points) {
            nearest = qMin(nearest, QLineF(pos, point).length());
        }
        result = qMax(result, nearest);
    }
    return result;
}

/**
 * Returns the largest distance in pt between both paths.
 */
static qreal difference(const QPainterPath & lhs, const QPainterPath & rhs)
{
    return qMax(maximumDistance(lhs, rhs), maximumDistance(rhs, lhs));
}

static QString tikzPath(tikz::ui::Document * doc)
{
    const QString code = doc->tikzCode();
    const int start = code.indexOf("\\draw") + 6;
    // the unit of the origin does not matter
    return code.mid(start, code.indexOf(';', start) - start).replace("(0pt, 0pt)", "(0cm, 0cm)");
}

void PathOperationsTest::initTestCase()
{
    // load ../data/properties.json, which is relative to the current folder
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("PathOperationsTest.cpp")).absolutePath()));
    QVERIFY(propertyManager().info("text").isValid());
}

void PathOperationsTest::testConvert_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<tikz::SegmentType>("type");
    QTest::addColumn<QString>("expected");

    const QString line = "(0cm, 0cm) -- (3cm, 3cm)";
    const QString bend = "(0cm, 0cm) to[bend left=30, looseness=1.5] (3cm, 0cm)";
    const QString inOut = "(0cm, 0cm) to[out=20, in=90, looseness=1.2] (3cm, 1cm)";
    const QString bezier = "(0cm, 0cm) .. controls +(1cm, 1cm) and +(-1cm, 1cm) .. (3cm, 0cm)";

    QTest::newRow("line to bend") << line << tikz::SegmentType::BendCurve
        << "(0cm, 0cm) to[bend left=0] (3cm, 3cm)";
    QTest::newRow("line to in-out") << line << tikz::SegmentType::InOutCurve
        << "(0cm, 0cm) to[out=45, in=-135] (3cm, 3cm)";
    QTest::newRow("line to bezier") << line << tikz::SegmentType::BezierCurve
        << "(0cm, 0cm) .. controls +(1cm, 1cm) and +(-1cm, -1cm) .. (3cm, 3cm)";
    QTest::newRow("bend to in-out") << bend << tikz::SegmentType::InOutCurve
        << "(0cm, 0cm) to[out=30, in=150, looseness=1.5] (3cm, 0cm)";
    QTest::newRow("bend to bezier") << bend << tikz::SegmentType::BezierCurve << QString();
    QTest::newRow("in-out to bezier") << inOut << tikz::SegmentType::BezierCurve << QString();
    QTest::newRow("bezier to in-out") << bezier << tikz::SegmentType::InOutCurve << QString();
    QTest::newRow("bezier to bend") << bezier << tikz::SegmentType::BendCurve << QString();
    QTest::newRow("same type") << bend << tikz::SegmentType::BendCurve
        << "(0cm, 0cm) to[bend left=30, looseness=1.5] (3cm, 0cm)";
    QTest::newRow("anchor") << "a.east to[bend left=30] (5cm, 0cm)" << tikz::SegmentType::BezierCurve << QString();
    QTest::newRow("node without anchor") << "a -- (5cm, 0cm)" << tikz::SegmentType::BendCurve
        << "(a) to[bend left=0] (5cm, 0cm)";
}

void PathOperationsTest::testConvert()
{
    QFETCH(QString, path);
    QFETCH(tikz::SegmentType, type);
    QFETCH(QString, expected);

    const auto doc = createDocument(path);
    QVERIFY(doc);
    auto item = doc->pathItems().first();
    const PathGeometry geometry = item->geometry();

    item->path()->setData(PathOperations::convertSegment(item->path()->data(), geometry, 0, type));
    QVERIFY(segmentType(item->path()->data().segments[0]) == type);
    if (!expected.isEmpty()) {
        QCOMPARE(tikzPath(doc.get()), expected);
    }
    const qreal maximum = difference(item->geometry().path(), geometry.path());
    QVERIFY2(maximum < 0.05, qPrintable(QString::number(maximum)));
}

void PathOperationsTest::testConvertToLine()
{
    // the line that closes the path becomes a segment of its own
    const auto doc = createDocument("(0cm, 0cm) to[bend left=20] (1cm, 0cm) -- (1cm, 1cm) -- cycle");
    QVERIFY(doc);
    auto item = doc->pathItems().first();
    auto path = item->path();
    path->setData(PathOperations::convertSegment(path->data(), item->geometry(), 0, tikz::SegmentType::HVLine));
    path->setData(PathOperations::convertSegment(path->data(), item->geometry(), 2, tikz::SegmentType::VHLine));
    QCOMPARE(tikzPath(doc.get()), QString("(0cm, 0cm) -| (1cm, 0cm) -- (1cm, 1cm) |- (0cm, 0cm) -- cycle"));
}

void PathOperationsTest::testInsertPoint_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<int>("segment");
    QTest::addColumn<QPointF>("pos"); // in cm
    QTest::addColumn<QString>("expected");

    QTest::newRow("line") << "(0cm, 0cm) -- (4cm, 0cm)" << 0 << QPointF(1, 0.1)
        << "(0cm, 0cm) -- (1cm, 0cm) -- (4cm, 0cm)";
    QTest::newRow("second line") << "(0cm, 0cm) -- (4cm, 0cm) -- (4cm, 4cm)" << 1 << QPointF(4, 3)
        << "(0cm, 0cm) -- (4cm, 0cm) -- (4cm, 3cm) -- (4cm, 4cm)";
    QTest::newRow("closing line") << "(0cm, 0cm) -- (4cm, 0cm) -- (0cm, 4cm) -- cycle" << 2 << QPointF(0, 1)
        << "(0cm, 0cm) -- (4cm, 0cm) -- (0cm, 4cm) -- (0cm, 1cm) -- (0cm, 0cm) -- cycle";
    QTest::newRow("hv, horizontal") << "(0cm, 0cm) -| (4cm, 4cm)" << 0 << QPointF(1, 0)
        << "(0cm, 0cm) -| (1cm, 0cm) -| (4cm, 4cm)";
    QTest::newRow("hv, vertical") << "(0cm, 0cm) -| (4cm, 4cm)" << 0 << QPointF(4, 1)
        << "(0cm, 0cm) -| (4cm, 1cm) -| (4cm, 4cm)";
    QTest::newRow("vh") << "(0cm, 0cm) |- (4cm, 4cm)" << 0 << QPointF(2, 4)
        << "(0cm, 0cm) |- (2cm, 4cm) |- (4cm, 4cm)";
    QTest::newRow("bend") << "(0cm, 0cm) to[bend left=60] (4cm, 0cm)" << 0 << QPointF(1, 1) << QString();
    QTest::newRow("in-out") << "(0cm, 0cm) to[out=60, in=200] (4cm, 0cm)" << 0 << QPointF(3, 0) << QString();
    QTest::newRow("bezier") << "(0cm, 0cm) .. controls +(1cm, 2cm) and +(0cm, 1cm) .. (4cm, 0cm)" << 0
        << QPointF(2, 1) << QString();
    QTest::newRow("node") << "a to[bend left=60] (4cm, 0cm)" << 0 << QPointF(3, 2) << QString();
}

void PathOperationsTest::testInsertPoint()
{
    QFETCH(QString, path);
    QFETCH(int, segment);
    QFETCH(QPointF, pos);
    QFETCH(QString, expected);

    const auto doc = createDocument(path);
    QVERIFY(doc);
    auto item = doc->pathItems().first();
    const PathGeometry geometry = item->geometry();
    const int pointCount = item->path()->data().pointCount();

    const QPointF scenePos = tikz::Pos(pos, tikz::Unit::Centimeter);
    item->path()->setData(PathOperations::insertPoint(item->path()->data(), geometry, segment, scenePos));
    if (!expected.isEmpty()) {
        QCOMPARE(tikzPath(doc.get()), expected);
    } else {
        QCOMPARE(item->path()->data().pointCount(), pointCount + 1);
        // the new point is on the old curve
        const QPointF point = item->geometry().pointPos(segment + 1);
        QVERIFY(QLineF(point, scenePos).length() < 30);
        QVERIFY(QLineF(point, geometry.pointPos(0)).length() > 10);
    }

    // A Bézier curve touches the border of a node somewhere else than other curves
    const qreal allowed = path.startsWith('a') ? 1.5 : 0.1;
    const qreal maximum = difference(item->geometry().path(), geometry.path());
    QVERIFY2(maximum < allowed, qPrintable(QString::number(maximum)));
}

void PathOperationsTest::testRemovePoint_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<int>("point");
    QTest::addColumn<QString>("expected");

    const QString path = "(0cm, 0cm) -- (1cm, 0cm) -| (2cm, 2cm) to[bend left=30] (3cm, 0cm)";
    QTest::newRow("first") << path << 0 << "(1cm, 0cm) -| (2cm, 2cm) to[bend left=30] (3cm, 0cm)";
    QTest::newRow("different types") << path << 1 << "(0cm, 0cm) -- (2cm, 2cm) to[bend left=30] (3cm, 0cm)";
    QTest::newRow("last") << path << 3 << "(0cm, 0cm) -- (1cm, 0cm) -| (2cm, 2cm)";
    QTest::newRow("same lines") << "(0cm, 0cm) -| (1cm, 1cm) -| (2cm, 2cm)" << 1 << "(0cm, 0cm) -| (2cm, 2cm)";
    QTest::newRow("same bends") << "(0cm, 0cm) to[bend left=30] (1cm, 1cm) to[bend left=30] (2cm, 2cm)" << 1
        << "(0cm, 0cm) to[bend left=30] (2cm, 2cm)";
    QTest::newRow("in-out") << "(0cm, 0cm) to[out=10, in=20] (1cm, 1cm) to[out=30, in=40] (2cm, 2cm)" << 1
        << "(0cm, 0cm) to[out=10, in=40] (2cm, 2cm)";
    QTest::newRow("bezier") << "(0cm, 0cm) .. controls +(1cm, 0cm) and +(2cm, 0cm) .. (1cm, 1cm)"
                               " .. controls +(3cm, 0cm) and +(4cm, 0cm) .. (2cm, 2cm)" << 1
        << "(0cm, 0cm) .. controls +(1cm, 0cm) and +(4cm, 0cm) .. (2cm, 2cm)";
    QTest::newRow("closed") << "(0cm, 0cm) -- (1cm, 0cm) -- (1cm, 1cm) -- cycle" << 0
        << "(1cm, 0cm) -- (1cm, 1cm) -- cycle";
}

void PathOperationsTest::testRemovePoint()
{
    QFETCH(QString, path);
    QFETCH(int, point);
    QFETCH(QString, expected);

    const auto doc = createDocument(path);
    QVERIFY(doc);
    auto item = doc->pathItems().first();
    item->path()->setData(PathOperations::removePoint(item->path()->data(), point));
    QCOMPARE(tikzPath(doc.get()), expected);
}

void PathOperationsTest::testBendSegment()
{
    const auto doc = createDocument("(0cm, 0cm) -- (4cm, 0cm)");
    QVERIFY(doc);
    auto item = doc->pathItems().first();

    // the middle of the curve follows the mouse
    for (const qreal y : {0.3, 1.0, -0.5, 3.0}) {
        const QPointF pos = tikz::Pos(2, y, tikz::Unit::Centimeter);
        item->path()->setData(PathOperations::bendSegment(item->path()->data(), item->geometry(), 0, pos, 0.0));
        QVERIFY(segmentType(item->path()->data().segments[0]) == tikz::SegmentType::BendCurve);
        const QPointF middle = item->geometry().path().pointAtPercent(0.5);
        QVERIFY2(QLineF(middle, pos).length() < 0.3, qPrintable(QString::number(QLineF(middle, pos).length())));
    }

    // steps of 15 degree. No bend is a line again.
    item->path()->setData(PathOperations::convertSegment(item->path()->data(), item->geometry(), 0, tikz::SegmentType::Line));
    item->path()->setData(PathOperations::bendSegment(item->path()->data(), item->geometry(), 0,
                                                      tikz::Pos(2, 0.55, tikz::Unit::Centimeter), 15.0));
    QCOMPARE(tikzPath(doc.get()), QString("(0cm, 0cm) to[bend left=30] (4cm, 0cm)"));
    item->path()->setData(PathOperations::bendSegment(item->path()->data(), item->geometry(), 0,
                                                      tikz::Pos(2, 0.01, tikz::Unit::Centimeter), 15.0));
    QCOMPARE(tikzPath(doc.get()), QString("(0cm, 0cm) -- (4cm, 0cm)"));
}

void PathOperationsTest::testMoveControlPoint()
{
    const auto doc = createDocument("(0cm, 0cm) to[out=0, in=180] (4cm, 0cm)"
                                    " .. controls +(1cm, 0cm) and +(0cm, 1cm) .. (6cm, 2cm)");
    QVERIFY(doc);
    auto item = doc->pathItems().first();
    const auto move = [item](int segment, bool first, const tikz::Pos & pos) {
        item->path()->setData(PathOperations::moveControlPoint(item->path()->data(), item->geometry(),
                                                               segment, first, pos, 15.0));
    };

    // 0.3915 * 4cm * looseness = 2.349cm
    move(0, true, tikz::Pos(0, 2.349, tikz::Unit::Centimeter));
    move(0, false, tikz::Pos(3.95, 2.349, tikz::Unit::Centimeter));
    move(1, true, tikz::Pos(4, 1, tikz::Unit::Centimeter));
    move(1, false, tikz::Pos(5, 2, tikz::Unit::Centimeter));
    QCOMPARE(tikzPath(doc.get()), QString("(0cm, 0cm) to[out=90, in=90, looseness=1.5] (4cm, 0cm)"
                                          " .. controls +(0cm, 1cm) and +(-1cm, 0cm) .. (6cm, 2cm)"));
}

// kate: indent-width 4; replace-tabs on;
