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

#include "PathTest.h"

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/Path.h>

#include <QtTest/QTest>
#include <QAbstractItemModel>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>

QTEST_MAIN(PathTest)

using namespace tikz::core;

static MetaPos cm(Document * doc, qreal x, qreal y)
{
    MetaPos pos(doc);
    pos.setPos(tikz::Pos(x, y, tikz::Unit::Centimeter));
    return pos;
}

static MetaPos at(Node * node, const QString & anchor = QString())
{
    MetaPos pos(node->document());
    pos.setNode(node);
    pos.setAnchor(anchor);
    return pos;
}

/**
 * Returns a path that contains all types of segments.
 */
static PathData allSegments(Document * doc, Node * node)
{
    PathData data(doc);
    data.start = cm(doc, 1, 2);
    data.segments.push_back(LineSegment{at(node)});
    data.segments.push_back(HVLineSegment{at(node, "north")});
    data.segments.push_back(VHLineSegment{cm(doc, 3, 4)});
    data.segments.push_back(BendSegment{cm(doc, 5, 6), -20, 1.5});
    data.segments.push_back(InOutSegment{cm(doc, 7, 8), 10, 200, 0.5});
    data.segments.push_back(BezierSegment{tikz::Pos(1, 0, tikz::Unit::Centimeter),
                                          tikz::Pos(0, -1, tikz::Unit::Centimeter), cm(doc, 9, 10)});
    data.closed = true;
    return data;
}

void PathTest::initTestCase()
{
    // load ../data/properties.json, which is relative to the current folder
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("PathTest.cpp")).absolutePath()));
}

void PathTest::testSegments()
{
    Document doc;
    PathData data = allSegments(&doc, doc.createNode());

    QCOMPARE(data.pointCount(), 7);
    QCOMPARE(data.point(0), cm(&doc, 1, 2));
    QCOMPARE(data.point(3), cm(&doc, 3, 4));
    QCOMPARE(data.point(6), cm(&doc, 9, 10));
    QVERIFY(segmentType(data.segments[1]) == tikz::SegmentType::HVLine);
    QVERIFY(segmentType(data.segments[5]) == tikz::SegmentType::BezierCurve);

    PathData other = data;
    QVERIFY(other == data);
    other.setPoint(4, cm(&doc, 0, 0));
    QVERIFY(other != data);
    QVERIFY(segmentType(other.segments[3]) == tikz::SegmentType::BendCurve);
    QCOMPARE(segmentEnd(other.segments[3]), cm(&doc, 0, 0));

    for (int i = 0; i <= 5; ++i) {
        const auto type = static_cast<tikz::SegmentType>(i);
        QVERIFY(segmentType(createSegment(type, cm(&doc, 1, 1))) == type);
        QVERIFY(tikz::toEnum<tikz::SegmentType>(tikz::toString(type)) == type);
    }
}

void PathTest::testUndo()
{
    Document doc;
    auto path = doc.createPath();
    const Uid uid = path->uid();
    QCOMPARE(path->data(), PathData(&doc));

    const PathData data = allSegments(&doc, doc.createNode());
    path->setData(data);
    QVERIFY(path->data() == data);

    PathData shorter = data;
    shorter.segments.pop_back();
    shorter.closed = false;
    path->setData(shorter);

    doc.undo();
    QVERIFY(path->data() == data);
    doc.undo();
    QVERIFY(path->data() == PathData(&doc));

    // the path is deleted and created again
    doc.undo(); // node
    doc.undo(); // path
    QCOMPARE(doc.paths().size(), 0);
    for (int i = 0; i < 4; ++i) {
        doc.redo();
    }
    QVERIFY(uid.entity<Path>()->data() == shorter);

    // setting the same data does not create an undo item
    QVERIFY(! doc.redoAvailable());
    doc.undo();
    uid.entity<Path>()->setData(uid.entity<Path>()->data());
    QVERIFY(doc.redoAvailable());
}

void PathTest::testMerge()
{
    Document doc;
    auto path = doc.createPath();

    // same as dragging a point with the mouse
    const int oldCount = doc.historyModel()->rowCount();
    doc.beginTransaction("Move Point");
    for (int i = 1; i <= 5; ++i) {
        PathData data = path->data();
        data.start = cm(&doc, i, 0);
        path->setData(data);
    }
    doc.finishTransaction();

    const auto model = doc.historyModel();
    QCOMPARE(model->rowCount(), oldCount + 1);
    QCOMPARE(model->rowCount(model->index(oldCount, 0)), 1);

    QCOMPARE(path->data().start, cm(&doc, 5, 0));
    doc.undo();
    QCOMPARE(path->data().start, cm(&doc, 0, 0));
    doc.redo();
    QCOMPARE(path->data().start, cm(&doc, 5, 0));

    // a canceled transaction changes nothing
    doc.beginTransaction("Move Point");
    PathData data = path->data();
    data.start = cm(&doc, 7, 0);
    path->setData(data);
    doc.cancelTransaction();
    path->setData(data);
    doc.finishTransaction();
    QCOMPARE(path->data().start, cm(&doc, 5, 0));
}

void PathTest::testChangedSignal()
{
    // views rely on this signal, also if entities are created and deleted
    Document doc;
    QSignalSpy spy(&doc, &ConfigObject::changed);
    doc.createNode();
    QCOMPARE(spy.count(), 1);
    doc.undo();
    QCOMPARE(spy.count(), 2);
    doc.redo();
    QCOMPARE(spy.count(), 3);
    doc.deleteEntity(doc.nodes().first().entity());
    QCOMPARE(spy.count(), 4);
}

void PathTest::testNodeChanges()
{
    Document doc;
    auto a = doc.createNode();
    auto b = doc.createNode();
    auto path = doc.createPath();

    PathData data(&doc);
    data.start = at(a);
    data.segments.push_back(LineSegment{at(b)});
    data.segments.push_back(LineSegment{at(a)});
    path->setData(data);

    // the path follows its nodes, and only changes once per node
    QSignalSpy spy(path, &Path::changed);
    a->setPos(tikz::Pos(1, 0));
    QCOMPARE(spy.count(), 1);
    b->setPos(tikz::Pos(2, 0));
    QCOMPARE(spy.count(), 2);

    // not connected anymore
    data.segments[0] = LineSegment{cm(&doc, 1, 1)};
    path->setData(data);
    spy.clear();
    b->setPos(tikz::Pos(3, 0));
    QCOMPARE(spy.count(), 0);
    a->setPos(tikz::Pos(4, 0));
    QCOMPARE(spy.count(), 1);
}

void PathTest::testDeleteNode()
{
    Document doc;
    auto node = doc.createNode();
    node->setPos(tikz::Pos(3, 4, tikz::Unit::Centimeter));
    const Uid uid = node->uid();

    auto path = doc.createPath();
    const PathData data = allSegments(&doc, node);
    path->setData(data);

    // all points keep their position
    doc.deleteEntity(node);
    PathData expected = data;
    expected.setPoint(1, cm(&doc, 3, 4));
    expected.setPoint(2, cm(&doc, 3, 4));
    QVERIFY(path->data() == expected);

    // undo attaches the path to the new node object
    doc.undo();
    QVERIFY(path->data() == data);
    QSignalSpy spy(path, &Path::changed);
    uid.entity<Node>()->setPos(tikz::Pos(0, 0));
    QCOMPARE(spy.count(), 1);

    doc.undo();
    doc.redo();
    QVERIFY(path->data() == data);
}

void PathTest::testSaveAndLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("path.tikzkit"));

    Document doc;
    auto path = doc.createPath();
    path->setData(allSegments(&doc, doc.createNode()));
    QVERIFY(doc.saveAs(url));

    Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(loaded.paths().size(), 1);
    auto loadedPath = loaded.paths().first().entity<Path>();
    QCOMPARE(loadedPath->data().save(), path->data().save());
    QCOMPARE(loaded.tikzCode(), doc.tikzCode());

    // the loaded path follows its node
    QSignalSpy spy(loadedPath, &Path::changed);
    loaded.nodes().first().entity<Node>()->setPos(tikz::Pos(1, 0));
    QCOMPARE(spy.count(), 1);
}

void PathTest::testLoadOldFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fileName = dir.filePath("old.tikzkit");

    // without segments, and with a style property that does not exist anymore
    QFile file(fileName);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(R"json({
        "node-ids": "2", "path-ids": "4", "style-ids": "3,5", "document-style": {},
        "nodes": { "node-2": { "uid": "2", "entityType": "Node", "objectName": "n1",
            "data": { "pos": "(1cm, 1cm)", "style": "3", "text": "" } } },
        "paths": { "path-4": { "uid": "4", "entityType": "Path", "objectName": "Path 4",
            "data": { "start": "(2.north)", "end": "(3cm, 4cm)", "style": "5" } } },
        "styles": {
            "style-3": { "uid": "3", "entityType": "Style", "objectName": "", "data": {} },
            "style-5": { "uid": "5", "entityType": "Style", "objectName": "", "data": { "bendAngle": 20 } } }
    })json");
    file.close();

    Document doc;
    QVERIFY(doc.load(QUrl::fromLocalFile(fileName)));
    QCOMPARE(doc.paths().size(), 1);

    const PathData & data = doc.paths().first().entity<Path>()->data();
    QCOMPARE(data.pointCount(), 2);
    QCOMPARE(data.start, at(doc.nodes().first().entity<Node>(), "north"));
    QVERIFY(segmentType(data.segments[0]) == tikz::SegmentType::Line);
    QCOMPARE(data.point(1), cm(&doc, 3, 4));
    QVERIFY(! data.closed);
}

void PathTest::testTikzCode()
{
    Document doc;
    auto path = doc.createPath();
    path->setData(allSegments(&doc, doc.createNode()));

    const QString code = doc.tikzCode();
    const QString expected =
        "\\draw (1cm, 2cm) -- (n1) -| (n1.north) |- (3cm, 4cm)"
        " to[bend right=20, looseness=1.5] (5cm, 6cm)"
        " to[out=10, in=200, looseness=0.5] (7cm, 8cm)"
        " .. controls +(1cm, 0cm) and +(0cm, -1cm) .. (9cm, 10cm) -- cycle;";
    QVERIFY2(code.contains(expected), qPrintable(code));
}

// kate: indent-width 4; replace-tabs on;
