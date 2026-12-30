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

#include "PathGeometryTest.h"
#include "ShapeParser.h"

#include <tikz/core/PropertyManager.h>
#include <tikz/ui/Document.h>
#include <tikz/ui/PathGeometry.h>
#include <tikz/ui/PathItem.h>

#include <QtTest/QTest>
#include <QDir>
#include <QTemporaryDir>

#include <cmath>

QTEST_MAIN(PathGeometryTest)

// three rectangles of size 20pt x 10pt, all other values are 0
static const char s_nodes[] = R"(
document
    lineWidth = 0pt
    innerSep = 0pt
    outerSep = 0pt
    minimumWidth = 20pt
    minimumHeight = 10pt
    shape = rectangle
node a
    pos = (0pt, 0pt)
node b
    pos = (100pt, 50pt)
node r
    pos = (0pt, 100pt)
    rotation = 30
)";

static std::unique_ptr<tikz::ui::Document> createDocument(const QString & text)
{
    QTemporaryDir dir;
    QFile file(dir.filePath("path.tkz"));
    if (!file.open(QIODevice::WriteOnly)) {
        return nullptr;
    }
    file.write(text.toUtf8());
    file.close();

    ShapeParser parser;
    auto doc = parser.parse(file.fileName());
    if (!doc) {
        qWarning() << parser.errorString();
    }
    return doc;
}

static QString toString(const QPainterPath & path)
{
    QStringList list;
    for (int i = 0; i < path.elementCount(); ++i) {
        const auto e = path.elementAt(i);
        if (e.type != QPainterPath::CurveToDataElement) {
            list << (e.type == QPainterPath::MoveToElement ? "M" : e.type == QPainterPath::LineToElement ? "L" : "C");
        }
        list << QString::number(e.x, 'f', 2) << QString::number(e.y, 'f', 2);
    }
    return list.join(' ');
}

/**
 * Compare the numbers of both paths. TeX computes with a low precision.
 */
static bool isSimilar(const QString & path, const QString & texPath)
{
    const QStringList list = path.split(' ');
    const QStringList texList = texPath.split(' ');
    if (list.size() != texList.size()) {
        return false;
    }
    for (int i = 0; i < list.size(); ++i) {
        bool ok = false;
        const qreal number = texList[i].toDouble(&ok);
        if (ok ? std::abs(list[i].toDouble() - number) > 0.031 : list[i] != texList[i]) {
            return false;
        }
    }
    return true;
}

void PathGeometryTest::initTestCase()
{
    // load ../data/properties.json, which is relative to the current folder
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("PathGeometryTest.cpp")).absolutePath()));
    QVERIFY(tikz::core::propertyManager().info("text").isValid());
}

// The expected coordinates are the ones pgf writes to the PDF file for
//     \draw[shorten <=start, shorten >=end] path;
// Lines without length are omitted, and "-- cycle" is shown as a line.
void PathGeometryTest::testCourse_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<QString>("shortenStart");
    QTest::addColumn<QString>("shortenEnd");
    QTest::addColumn<QString>("texPath");

    QTest::newRow("a -- b -- (100pt, 0pt)")
        << "a -- b -- (100pt, 0pt)" << "0pt" << "0pt"
        << "M 10.00 5.00 L 90.00 45.00 M 100.00 45.00 L 100.00 0.00";
    QTest::newRow("a to[bend left=30] b -- (100pt, 0pt)")
        << "a to[bend left=30] b -- (100pt, 0pt)" << "0pt" << "0pt"
        << "M 3.30 5.00 C 23.73 37.37 51.75 52.11 90.00 50.60 L 100.00 0.00";
    QTest::newRow("a to[out=0,in=180] b -- (100pt, 0pt)")
        << "a to[out=0,in=180] b -- (100pt, 0pt)" << "0pt" << "0pt"
        << "M 10.00 0.00 C 46.95 0.00 53.05 50.00 90.00 50.00 M 100.00 45.00 L 100.00 0.00";
    QTest::newRow("a to[bend left=30] b to[bend left=30] (100pt, 0pt)")
        << "a to[bend left=30] b to[bend left=30] (100pt, 0pt)" << "0pt" << "0pt"
        << "M 3.30 5.00 C 23.73 37.37 51.75 52.11 90.00 50.60 C 103.25 35.45 106.49 19.05 100.00 0.00";
    QTest::newRow("a to[bend left=30] b to[out=0,in=90] (150pt, 0pt)")
        << "a to[bend left=30] b to[out=0,in=90] (150pt, 0pt)" << "0pt" << "0pt"
        << "M 3.30 5.00 C 23.73 37.37 51.75 52.11 90.00 50.60 C 120.68 50.60 150.00 30.68 150.00 0.00";
    QTest::newRow("a to[bend left=30] b -- (100pt, 0pt) -- cycle")
        << "a to[bend left=30] b -- (100pt, 0pt) -- cycle" << "0pt" << "0pt"
        << "M 3.30 5.00 C 23.73 37.37 51.75 52.11 90.00 50.60 L 100.00 0.00 L 3.30 5.00";
    QTest::newRow("(0pt, 0pt) to[bend left=30] (100pt, 0pt) -- (100pt, 50pt)")
        << "(0pt, 0pt) to[bend left=30] (100pt, 0pt) -- (100pt, 50pt)" << "0pt" << "0pt"
        << "M 0.00 0.00 C 33.77 19.50 66.23 19.50 100.00 0.00 L 100.00 50.00";
    QTest::newRow("(0pt, 0pt) to[out=60,in=120,looseness=1.5] (100pt, 30pt)")
        << "(0pt, 0pt) to[out=60,in=120,looseness=1.5] (100pt, 30pt)" << "0pt" << "0pt"
        << "M 0.00 0.00 C 30.56 52.92 69.44 82.92 100.00 30.00";
    QTest::newRow("r to[out=60,in=120] a")
        << "r to[out=60,in=120] a" << "0pt" << "0pt"
        << "M 3.99 108.08 C 19.73 139.94 -22.61 39.17 -2.89 5.00";
    QTest::newRow("r to[bend left=20] b")
        << "r to[bend left=20] b" << "0pt" << "0pt"
        << "M 8.33 99.04 C 46.11 94.49 69.25 82.76 95.27 55.00";
    QTest::newRow("a .. controls +(10pt, 40pt) and +(-10pt, 40pt) .. b -- (100pt, 0pt)")
        << "a .. controls +(10pt, 40pt) and +(-10pt, 40pt) .. b -- (100pt, 0pt)" << "0pt" << "0pt"
        << "M 1.25 5.00 C 10.00 40.00 90.00 90.00 98.75 55.00 M 100.00 45.00 L 100.00 0.00";
    QTest::newRow("a.north .. controls +(10pt, 40pt) and +(-10pt, 40pt) .. b.west")
        << "a.north .. controls +(10pt, 40pt) and +(-10pt, 40pt) .. b.west" << "0pt" << "0pt"
        << "M 0.00 5.00 C 10.00 45.00 80.00 90.00 90.00 50.00";
    QTest::newRow("(0pt, 0pt) .. controls +(10pt, 40pt) and +(-10pt, 40pt) .. (100pt, 0pt) [shorten >=5pt]")
        << "(0pt, 0pt) .. controls +(10pt, 40pt) and +(-10pt, 40pt) .. (100pt, 0pt)" << "0pt" << "5pt"
        << "M 0.00 0.00 C 10.00 40.00 90.00 40.00 98.79 4.85";
    QTest::newRow("(0pt, 0pt) .. controls +(10pt, 40pt) and +(0pt, 0pt) .. (100pt, 0pt) [shorten >=5pt]")
        << "(0pt, 0pt) .. controls +(10pt, 40pt) and +(0pt, 0pt) .. (100pt, 0pt)" << "0pt" << "5pt"
        << "M 0.00 0.00 C 10.00 40.00 100.00 0.00 95.43 2.03";
    QTest::newRow("a -- b -- (100pt, 0pt) [shorten <=5pt,shorten >=5pt]")
        << "a -- b -- (100pt, 0pt)" << "5pt" << "5pt"
        << "M 10.00 5.00 L 90.00 45.00 M 100.00 40.00 L 100.00 5.00";
    QTest::newRow("(0pt, 0pt) -| (100pt, 40pt) [shorten <=5pt,shorten >=5pt]")
        << "(0pt, 0pt) -| (100pt, 40pt)" << "5pt" << "5pt"
        << "M 5.00 0.00 L 100.00 0.00 L 100.00 35.00";
    QTest::newRow("(0pt, 0pt) -- (100pt, 40pt) -- (100pt, 0pt) -- cycle [shorten <=5pt,shorten >=5pt]")
        << "(0pt, 0pt) -- (100pt, 40pt) -- (100pt, 0pt) -- cycle" << "5pt" << "5pt"
        << "M 0.00 0.00 L 100.00 40.00 L 100.00 0.00 L 0.00 0.00";
    QTest::newRow("(0pt, 0pt) -- (0pt, 0pt) -- (100pt, 0pt) [shorten <=5pt]")
        << "(0pt, 0pt) -- (0pt, 0pt) -- (100pt, 0pt)" << "5pt" << "0pt"
        << "M 0.00 5.00 L 0.00 0.00 L 100.00 0.00";
    QTest::newRow("(0pt, 0pt) -| (0pt, 40pt) [shorten >=5pt]")
        << "(0pt, 0pt) -| (0pt, 40pt)" << "0pt" << "5pt"
        << "M 0.00 0.00 L 0.00 35.00";
    QTest::newRow("(0pt, 0pt) |- (40pt, 0pt) [shorten <=5pt]")
        << "(0pt, 0pt) |- (40pt, 0pt)" << "5pt" << "0pt"
        << "M 0.00 5.00 L 0.00 0.00 L 40.00 0.00";
    QTest::newRow("a -| b")
        << "a -| b" << "0pt" << "0pt"
        << "M 10.00 0.00 L 100.00 0.00 L 100.00 45.00";
    QTest::newRow("a |- b -- cycle")
        << "a |- b -- cycle" << "0pt" << "0pt"
        << "M 0.00 5.00 L 0.00 50.00 L 90.00 50.00";
    QTest::newRow("a -- (100pt, 0pt) -- (100pt, 30pt) -- cycle")
        << "a -- (100pt, 0pt) -- (100pt, 30pt) -- cycle" << "0pt" << "0pt"
        << "M 10.00 0.00 L 100.00 0.00 L 100.00 30.00 L 10.00 0.00";
    QTest::newRow("a -- (100pt, 0pt) -- a -- cycle")
        << "a -- (100pt, 0pt) -- a -- cycle" << "0pt" << "0pt"
        << "M 10.00 0.00 L 100.00 0.00 L 10.00 0.00";
    QTest::newRow("a -- (100pt, 0pt) -- b -- a.north -- cycle")
        << "a -- (100pt, 0pt) -- b -- a.north -- cycle" << "0pt" << "0pt"
        << "M 10.00 0.00 L 100.00 0.00 L 100.00 45.00 M 90.00 45.50 L 0.00 5.00 L 90.00 45.50";
    QTest::newRow("a to[bend left=30] (0pt, 0pt)")
        << "a to[bend left=30] (0pt, 0pt)" << "0pt" << "0pt"
        << "M 0.00 0.00";
    QTest::newRow("a -- (0pt, 0pt)")
        << "a -- (0pt, 0pt)" << "0pt" << "0pt"
        << "M 0.00 0.00";
    QTest::newRow("a to[bend left=30] a")
        << "a to[bend left=30] a" << "0pt" << "0pt"
        << "M 0.00 0.00";
    QTest::newRow("(0pt, 0pt) .. controls +(0pt, 0pt) and +(-10pt, 40pt) .. (100pt, 0pt) [shorten <=5pt]")
        << "(0pt, 0pt) .. controls +(0pt, 0pt) and +(-10pt, 40pt) .. (100pt, 0pt)" << "5pt" << "0pt"
        << "M 4.57 2.03 C 90.00 40.00 90.00 40.00 100.00 0.00";
    QTest::newRow("(0pt, 0pt) .. controls +(0pt, 0pt) and +(-10pt, 40pt) .. (100pt, 0pt) [shorten >=5pt]")
        << "(0pt, 0pt) .. controls +(0pt, 0pt) and +(-10pt, 40pt) .. (100pt, 0pt)" << "0pt" << "5pt"
        << "M 0.00 0.00 C 0.00 0.00 90.00 40.00 98.79 4.85";
    QTest::newRow("(0pt, 0pt) .. controls +(0pt, 0pt) and +(-10pt, 40pt) .. (100pt, 0pt) [shorten <=5pt,shorten >=5pt]")
        << "(0pt, 0pt) .. controls +(0pt, 0pt) and +(-10pt, 40pt) .. (100pt, 0pt)" << "5pt" << "5pt"
        << "M 4.57 2.03 C 90.00 40.00 90.00 40.00 98.79 4.85";
}

void PathGeometryTest::testCourse()
{
    QFETCH(QString, path);
    QFETCH(QString, shortenStart);
    QFETCH(QString, shortenEnd);
    QFETCH(QString, texPath);

    const auto doc = createDocument(QString("%1\npath %2\nshortenStart = %3\nshortenEnd = %4\n")
                                        .arg(s_nodes, path, shortenStart, shortenEnd));
    QVERIFY(doc);
    QCOMPARE(doc->pathItems().size(), 1);

    const QString result = toString(doc->pathItems().first()->geometry().path());
    QVERIFY2(isSimilar(result, texPath), qPrintable("\nTikzKit: " + result + "\nTeX:     " + texPath));
}

void PathGeometryTest::testSegmentAt()
{
    const auto doc = createDocument(QString(s_nodes)
        + "path a -- (100pt, 0pt) -| (150pt, 50pt) to[bend left=30] (150pt, 150pt) -- cycle\n");
    QVERIFY(doc);
    const auto & geometry = doc->pathItems().first()->geometry();

    QCOMPARE(int(geometry.segments().size()), 4);
    QCOMPARE(geometry.segmentAt(QPointF(50, 3)), 0);
    QCOMPARE(geometry.segmentAt(QPointF(120, -3)), 1);
    QCOMPARE(geometry.segmentAt(QPointF(151, 30)), 1);
    QCOMPARE(geometry.segmentAt(QPointF(137, 100)), 2);
    QCOMPARE(geometry.segmentAt(QPointF(75, 77)), 3);

    // the points of nodes without anchor are on the border
    QCOMPARE(geometry.pointPos(0), QPointF(10, 0));
    QCOMPARE(geometry.pointPos(1), QPointF(100, 0));
    QCOMPARE(geometry.pointPos(3), QPointF(150, 150));
}

// kate: indent-width 4; replace-tabs on;
