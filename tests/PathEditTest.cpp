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

#include "PathEditTest.h"

#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/PropertyManager.h>
#include <tikz/core/Style.h>
#include <tikz/ui/Document.h>
#include <tikz/ui/Editor.h>
#include <tikz/ui/NodeItem.h>
#include <tikz/ui/PathGeometry.h>
#include <tikz/ui/PathItem.h>
#include <tikz/ui/PathSelection.h>
#include <tikz/ui/PropertyBrowser.h>
#include <tikz/ui/Renderer.h>
#include <tikz/ui/View.h>
#include <tikz/ui/ZoomController.h>

#include <QtTest/QTest>
#include <QtBoolPropertyManager>
#include <QtDoublePropertyManager>
#include <QtEnumPropertyManager>
#include <QtTreePropertyBrowser>
#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTreeWidget>

#include <memory>

QTEST_MAIN(PathEditTest)

using namespace tikz::core;
using namespace tikz::ui;

// current document and view
static std::unique_ptr<tikz::ui::Document> s_doc;
static std::unique_ptr<tikz::ui::View> s_view;
static Renderer * s_renderer = nullptr;
// number of paths that are part of each new document
static int s_pathCount = 0;

//
// helper functions. All positions are in cm.
//
static QPointF pt(qreal x, qreal y)
{
    return tikz::Pos(x, y, tikz::Unit::Centimeter);
}

static QPoint toView(const QPointF & scenePos)
{
    return s_renderer->mapFromScene(scenePos).toPoint();
}

static void move(const QPointF & scenePos)
{
    QTest::mouseMove(s_renderer->quickView(), toView(scenePos));
}

static void click(const QPointF & scenePos)
{
    move(scenePos);
    QTest::mouseClick(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
}

static void doubleClick(const QPointF & scenePos)
{
    // same events as from a real mouse, mouseDClick() only sends the third one
    click(scenePos);
    QTest::mouseDClick(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
    QTest::mouseRelease(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
}

static void press(const QPointF & scenePos)
{
    move(scenePos);
    QTest::mousePress(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
}

static void release(const QPointF & scenePos)
{
    QTest::mouseRelease(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
    QCoreApplication::processEvents();
}

static void drag(const QPointF & from, const QPointF & to)
{
    press(from);
    move((from + to) / 2.0);
    move(to);
    release(to);
}

static void key(Qt::Key key)
{
    QTest::keyClick(s_renderer->quickView(), key);
}

/**
 * Open the context menu at @p scenePos, and trigger the action @p name.
 */
static bool triggerMenu(const QPointF & scenePos, const QString & name)
{
    QTest::mouseClick(s_renderer->quickView(), Qt::RightButton, Qt::NoModifier, toView(scenePos));

    QPointer<QMenu> menu = s_view->findChild<QMenu *>("pathMenu");
    auto action = menu ? menu->findChild<QAction *>(name) : nullptr;
    const bool isEnabled = action && action->isEnabled();
    if (isEnabled) {
        action->trigger();
    }
    if (menu) {
        menu->close();
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    return isEnabled && !menu;
}

static PathItem * createPath(const std::vector<QPointF> & points)
{
    PathData data(s_doc.get());
    data.start.setPos(tikz::Pos(points[0], tikz::Unit::Centimeter));
    for (size_t i = 1; i < points.size(); ++i) {
        MetaPos pos(s_doc.get());
        pos.setPos(tikz::Pos(points[i], tikz::Unit::Centimeter));
        data.segments.push_back(LineSegment{pos});
    }
    auto item = s_doc->createPathItem();
    item->path()->setData(data);
    return item;
}

/**
 * Returns the TikZ code of the last path, without its options.
 */
static QString lastPath()
{
    const QString code = s_doc->tikzCode();
    const QString line = code.mid(code.lastIndexOf("\\draw")).section(';', 0, 0);
    // the unit of the origin does not matter
    return line.mid(line.indexOf(" (") + 1).replace("(0pt, 0pt)", "(0cm, 0cm)");
}

static int undoSteps()
{
    return s_doc->historyModel()->rowCount();
}

static QString lastUndoStep()
{
    return s_doc->historyModel()->index(undoSteps() - 1, 0).data().toString();
}

/**
 * Check, that the last change is exactly one undo step from @p before to @p after.
 */
#define VERIFY_UNDO_REDO(oldSteps, before, after) \
    QCOMPARE(lastPath(), QString(after)); \
    QCOMPARE(undoSteps(), oldSteps + 1); \
    s_doc->undo(); \
    QCOMPARE(lastPath(), QString(before)); \
    s_doc->redo(); \
    QCOMPARE(lastPath(), QString(after));

void PathEditTest::initTestCase()
{
    // do not depend on a graphics card
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    // load ../data/properties.json, which is relative to the current folder
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("PathEditTest.cpp")).absolutePath()));
    QVERIFY(propertyManager().info("text").isValid());

    // LaTeX creates temporary files in the current folder
    static QTemporaryDir dir;
    QVERIFY(QDir::setCurrent(dir.path()));
}

void PathEditTest::init()
{
    s_doc.reset(Editor::instance()->createDocument(nullptr));
    s_view.reset(s_doc->createView(nullptr));
    s_renderer = s_view->findChild<Renderer *>();
    QVERIFY(s_renderer);

    s_pathCount = s_doc->pathItems().size();
    s_view->resize(1000, 800);
    s_view->show();
    QVERIFY(QTest::qWaitForWindowExposed(s_view.get()));

    // the demo nodes are at (-3cm, 3cm) and (3cm, 3cm), so show the area below
    s_renderer->centerOn(pt(0, 0));
}

void PathEditTest::cleanup()
{
    s_view.reset();
    s_doc.reset();
}

void PathEditTest::testMovePoint()
{
    auto item = createPath({{0, 0}, {2, 0}, {2, -2}});
    const int steps = undoSteps();

    click(pt(1, 0));
    QVERIFY(item->isSelected());
    QCOMPARE(undoSteps(), steps);

    // a click on a handle does not change anything
    click(pt(2, 0));
    QCOMPARE(s_doc->pathSelection()->activePoint(), 1);
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (2cm, 0cm) -- (2cm, -2cm)"));
    QCOMPARE(undoSteps(), steps);

    // snaps to the grid
    drag(pt(2, 0), pt(3.02, 1.02));
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) -- (2cm, 0cm) -- (2cm, -2cm)",
                            "(0cm, 0cm) -- (3cm, 1cm) -- (2cm, -2cm)");

    // the handles follow
    s_doc->undo();
    drag(pt(2, 0), pt(1, -1));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (1cm, -1cm) -- (2cm, -2cm)"));
}

void PathEditTest::testMovePointToAnchor()
{
    // the anchors have a fixed size on the screen, and must not overlap
    s_view->zoomController()->setZoom(2.0);

    createPath({{0, 0}, {2, 0}});
    const auto nodeItem = s_doc->nodeItems().first();
    const int steps = undoSteps();
    click(pt(0.5, 0));

    drag(pt(2, 0), nodeItem->pos());
    // the center has an own anchor
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (n1.center)"));
    s_doc->undo();
    drag(pt(2, 0), nodeItem->anchor("east"));
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) -- (2cm, 0cm)", "(0cm, 0cm) -- (n1.east)");
}

void PathEditTest::testCancelMovePoint()
{
    const QString before = "(0cm, 0cm) -- (2cm, 0cm) -- (2cm, -2cm)";
    createPath({{0, 0}, {2, 0}, {2, -2}});
    const int steps = undoSteps();
    click(pt(1, 0));

    press(pt(2, 0));
    move(pt(3, 1));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (3cm, 1cm) -- (2cm, -2cm)"));
    key(Qt::Key_Escape);
    QCOMPARE(lastPath(), before);

    // nothing happens until the mouse button is released, the point stays active
    move(pt(4, 1));
    key(Qt::Key_Escape);
    QCOMPARE(lastPath(), before);
    release(pt(4, 1));
    QCOMPARE(lastPath(), before);
    QCOMPARE(undoSteps(), steps);
    QVERIFY(!s_doc->transactionRunning());
    QCOMPARE(s_doc->pathSelection()->activePoint(), 1);

    // the handle is back at its old position and still works
    drag(pt(2, 0), pt(3, 1));
    VERIFY_UNDO_REDO(steps, before, "(0cm, 0cm) -- (3cm, 1cm) -- (2cm, -2cm)");

    // without a pressed mouse button, Escape deactivates the point
    key(Qt::Key_Escape);
    QCOMPARE(s_doc->pathSelection()->activePoint(), -1);
}

void PathEditTest::testCancelCurve()
{
    const QString before = "(0cm, 0cm) -- (4cm, 0cm)";
    createPath({{0, 0}, {4, 0}});
    const int steps = undoSteps();
    click(pt(1, 0));

    // the line turns into a curve, and back
    press(pt(2, 0));
    move(pt(2, 1));
    QVERIFY(lastPath().contains("bend left"));
    key(Qt::Key_Escape);
    QCOMPARE(lastPath(), before);
    move(pt(2, 2));
    release(pt(2, 2));
    QCOMPARE(lastPath(), before);
    QCOMPARE(undoSteps(), steps);

    // control points
    QVERIFY(triggerMenu(pt(1, 0), "bezier"));
    const QString curve = lastPath();
    const auto control = s_doc->pathItems().last()->geometry().segments()[0].control1;
    press(control);
    move(pt(1, 2));
    QVERIFY(lastPath() != curve);
    key(Qt::Key_Escape);
    release(pt(1, 2));
    QCOMPARE(lastPath(), curve);
    QCOMPARE(undoSteps(), steps + 1);
}

void PathEditTest::testInsertAndDeletePoint()
{
    auto item = createPath({{0, 0}, {3, 0}, {3, -3}});
    int steps = undoSteps();
    click(pt(0.5, 0));

    doubleClick(pt(3, -2));
    QCOMPARE(item->path()->data().pointCount(), 4);
    QCOMPARE(undoSteps(), steps + 1);
    QCOMPARE(s_doc->pathSelection()->activePoint(), 2);

    // delete the new point
    steps = undoSteps();
    key(Qt::Key_Delete);
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (3cm, 0cm) -- (3cm, -3cm)"));
    QCOMPARE(undoSteps(), steps + 1);
    QCOMPARE(s_doc->pathSelection()->activePoint(), 1);
    s_doc->undo();
    QCOMPARE(item->path()->data().pointCount(), 4);
    s_doc->redo();

    // the start point
    click(pt(0, 0));
    QCOMPARE(s_doc->pathSelection()->activePoint(), 0);
    steps = undoSteps();
    key(Qt::Key_Delete);
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) -- (3cm, 0cm) -- (3cm, -3cm)", "(3cm, 0cm) -- (3cm, -3cm)");
}

void PathEditTest::testDeletePath()
{
    // without active point, Delete removes the entire path
    createPath({{0, 0}, {3, 0}, {3, -3}});
    QCOMPARE(s_doc->pathItems().size(), s_pathCount + 1);
    click(pt(3, 0));
    key(Qt::Key_Escape);
    QCOMPARE(s_doc->pathSelection()->activePoint(), -1);
    key(Qt::Key_Delete);
    QCOMPARE(s_doc->pathItems().size(), s_pathCount);
    QVERIFY(!s_doc->pathSelection()->path());

    s_doc->undo();
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (3cm, 0cm) -- (3cm, -3cm)"));

    // a path has at least two points
    createPath({{0, 1}, {3, 1}});
    click(pt(1, 1));
    click(pt(0, 1));
    QCOMPARE(s_doc->pathSelection()->activePoint(), 0);
    key(Qt::Key_Delete);
    QCOMPARE(s_doc->pathItems().size(), s_pathCount + 1);
}

void PathEditTest::testDeleteSeveralItems()
{
    createPath({{0, 0}, {3, 0}});
    createPath({{0, 1}, {3, 1}});
    const int steps = undoSteps();
    for (auto item : s_doc->pathItems()) {
        item->setSelected(true);
    }
    QVERIFY(!s_doc->pathSelection()->path());
    key(Qt::Key_Delete);
    QCOMPARE(s_doc->pathItems().size(), 0);
    QCOMPARE(undoSteps(), steps + 1);
    s_doc->undo();
    QCOMPARE(s_doc->pathItems().size(), s_pathCount + 2);
}

void PathEditTest::testActiveSegment()
{
    auto item = createPath({{0, 0}, {3, 0}, {3, -3}, {0, -3}});
    auto selection = s_doc->pathSelection();
    QCOMPARE(selection->activeSegment(), -1);

    click(pt(3, -2));
    QCOMPARE(selection->path(), item->path());
    QCOMPARE(selection->activeSegment(), 1);
    QCOMPARE(selection->activePoint(), -1);
    click(pt(2, -3));
    QCOMPARE(selection->activeSegment(), 2);

    // the segments at a point stay active, others do not
    click(pt(3, -3));
    QCOMPARE(selection->activePoint(), 2);
    QCOMPARE(selection->activeSegment(), 2);
    click(pt(3, 0));
    QCOMPARE(selection->activePoint(), 1);
    QCOMPARE(selection->activeSegment(), 0);

    // the active segment does not exist anymore
    click(pt(2, -3));
    PathData data = item->path()->data();
    data.segments.pop_back();
    item->path()->setData(data);
    QCOMPARE(selection->activeSegment(), 1);
    data.segments.clear();
    item->path()->setData(data);
    QCOMPARE(selection->activeSegment(), -1);

    // click on an empty area
    click(pt(-4, -4));
    QVERIFY(!selection->path());
    QCOMPARE(selection->activeSegment(), -1);
}

void PathEditTest::testContextMenu()
{
    createPath({{0, 0}, {3, 0}, {3, -3}});
    const QString oldPath = "(0cm, 0cm) -- (3cm, 0cm) -- (3cm, -3cm)";

    const QVector<QPair<QString, QString>> types = {
        {"-|", "(0cm, 0cm) -- (3cm, 0cm) -| (3cm, -3cm)"},
        {"|-", "(0cm, 0cm) -- (3cm, 0cm) |- (3cm, -3cm)"},
        {"bend", "(0cm, 0cm) -- (3cm, 0cm) to[bend left=0] (3cm, -3cm)"},
        {"in-out", "(0cm, 0cm) -- (3cm, 0cm) to[out=-90, in=90] (3cm, -3cm)"},
        {"bezier", "(0cm, 0cm) -- (3cm, 0cm) .. controls +(0cm, -1cm) and +(0cm, 1cm) .. (3cm, -3cm)"}
    };
    int steps = undoSteps();
    for (const auto & type : types) {
        QVERIFY(triggerMenu(pt(3, -2), type.first));
        VERIFY_UNDO_REDO(steps, oldPath, type.second);
        s_doc->undo();
    }

    QVERIFY(triggerMenu(pt(3, -2), "closed"));
    VERIFY_UNDO_REDO(steps, oldPath, oldPath + " -- cycle");
    QVERIFY(triggerMenu(pt(1.5, -1.5), "closed"));
    QCOMPARE(lastPath(), oldPath);

    // no point below the mouse
    QVERIFY(!triggerMenu(pt(3, -2), "removePoint"));
    steps = undoSteps();
    QVERIFY(triggerMenu(pt(3, 0), "removePoint"));
    VERIFY_UNDO_REDO(steps, oldPath, "(0cm, 0cm) -- (3cm, -3cm)");
    s_doc->undo();

    QVERIFY(triggerMenu(pt(3, -2), "insertPoint"));
    QCOMPARE(s_doc->pathItems().last()->path()->data().pointCount(), 4);
}

void PathEditTest::testBend()
{
    createPath({{0, 0}, {4, 0}, {4, -3}});
    const int steps = undoSteps();
    click(pt(1, 0));

    // the handle is in the middle
    drag(pt(2, 0), pt(2, 0.55));
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) -- (4cm, 0cm) -- (4cm, -3cm)",
                            "(0cm, 0cm) to[bend left=30] (4cm, 0cm) -- (4cm, -3cm)");

    // back to a line
    const QPointF middle = s_doc->pathItems().last()->geometry().segments()[0].path.pointAtPercent(0.5);
    drag(middle, pt(2, 0));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (4cm, 0cm) -- (4cm, -3cm)"));
}

void PathEditTest::testBendClosingLine()
{
    auto item = createPath({{0, 0}, {4, 0}, {4, -4}});
    PathData data = item->path()->data();
    data.closed = true;
    item->path()->setData(data);
    const int steps = undoSteps();

    click(pt(1, -1));
    QCOMPARE(s_doc->pathSelection()->activeSegment(), 2);
    drag(pt(2, -2), pt(1, -3));
    QCOMPARE(undoSteps(), steps + 1);
    QCOMPARE(item->path()->data().pointCount(), 4);
    QVERIFY(segmentType(item->path()->data().segments[2]) == tikz::SegmentType::BendCurve);
    QCOMPARE(segmentEnd(item->path()->data().segments[2]), item->path()->data().start);
    s_doc->undo();
    QVERIFY(item->path()->data() == data);
}

void PathEditTest::testControlPoints()
{
    createPath({{0, 0}, {3, 0}});
    QVERIFY(triggerMenu(pt(2.5, 0), "bezier"));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) .. controls +(1cm, 0cm) and +(-1cm, 0cm) .. (3cm, 0cm)"));

    int steps = undoSteps();
    drag(pt(1, 0), pt(1, 2));
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) .. controls +(1cm, 0cm) and +(-1cm, 0cm) .. (3cm, 0cm)",
                            "(0cm, 0cm) .. controls +(1cm, 2cm) and +(-1cm, 0cm) .. (3cm, 0cm)");
    drag(pt(2, 0), pt(3, -1));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) .. controls +(1cm, 2cm) and +(0cm, -1cm) .. (3cm, 0cm)"));

    // control points move together with their point
    drag(pt(3, 0), pt(4, 0));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) .. controls +(1cm, 2cm) and +(0cm, -1cm) .. (4cm, 0cm)"));
}

void PathEditTest::testInOutControlPoints()
{
    auto item = createPath({{0, 0}, {4, 0}});
    QVERIFY(triggerMenu(pt(3, 0), "in-out"));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) to[out=0, in=180] (4cm, 0cm)"));

    const int steps = undoSteps();
    drag(item->geometry().segments()[0].control1, pt(0.05, 1.57));
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) to[out=0, in=180] (4cm, 0cm)",
                            "(0cm, 0cm) to[out=90, in=180] (4cm, 0cm)");
}

void PathEditTest::testDrawPath()
{
    const int steps = undoSteps();
    s_view->setEditMode(TikzEditMode::ModePlaceEdge);

    click(pt(0, 0));
    click(pt(2, 0));
    move(pt(2, -1));
    // nothing changed so far
    QCOMPARE(undoSteps(), steps);
    QCOMPARE(s_doc->pathItems().size(), s_pathCount);

    click(pt(2, -2));
    key(Qt::Key_Return);
    QCOMPARE(undoSteps(), steps + 1);
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (2cm, 0cm) -- (2cm, -2cm)"));

    // edit the new path
    QVERIFY(s_view->editMode() == TikzEditMode::ModeSelect);
    QCOMPARE(s_doc->pathItems().size(), s_pathCount + 1);
    QCOMPARE(s_doc->pathSelection()->path(), s_doc->pathItems().last()->path());
    drag(pt(2, 0), pt(1, 1));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (1cm, 1cm) -- (2cm, -2cm)"));

    s_doc->undo();
    s_doc->undo();
    QCOMPARE(s_doc->pathItems().size(), s_pathCount);
    QVERIFY(!s_doc->pathSelection()->path());
    s_doc->redo();
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (2cm, 0cm) -- (2cm, -2cm)"));
}

void PathEditTest::testDrawClosedPath()
{
    s_view->setEditMode(TikzEditMode::ModePlaceEdge);
    click(pt(0, 0));
    click(pt(2, 0));
    // too few points to close the path
    click(pt(0, 0));
    key(Qt::Key_Backspace);
    click(pt(2, -2));
    click(pt(0, 0));
    QVERIFY(s_view->editMode() == TikzEditMode::ModeSelect);
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (2cm, 0cm) -- (2cm, -2cm) -- cycle"));
}

void PathEditTest::testDrawKeys()
{
    const int steps = undoSteps();
    s_view->setEditMode(TikzEditMode::ModePlaceEdge);

    // a single point is not a path
    click(pt(0, 0));
    key(Qt::Key_Return);
    QVERIFY(s_view->editMode() == TikzEditMode::ModePlaceEdge);

    // cancel the path, then leave the mode
    click(pt(1, 0));
    key(Qt::Key_Escape);
    QVERIFY(s_view->editMode() == TikzEditMode::ModePlaceEdge);
    key(Qt::Key_Backspace);
    key(Qt::Key_Escape);
    QVERIFY(s_view->editMode() == TikzEditMode::ModeSelect);
    QCOMPARE(undoSteps(), steps);

    // finish with a double click, which first is a normal click
    s_view->setEditMode(TikzEditMode::ModePlaceEdge);
    click(pt(0, -1));
    click(pt(1, -1));
    doubleClick(pt(3, -1));
    QCOMPARE(lastPath(), QString("(0cm, -1cm) -- (1cm, -1cm) -- (3cm, -1cm)"));
    QCOMPARE(undoSteps(), steps + 1);
}

void PathEditTest::testDrawAttachesNodes()
{
    auto node = s_doc->createNodeItem();
    node->setPos(tikz::Pos(-2, 0, tikz::Unit::Centimeter));
    node->style()->setShape(tikz::Shape::ShapeRectangle);
    node->style()->setMinimumWidth(2.0_cm);
    node->style()->setMinimumHeight(2.0_cm);
    const QString name = node->node()->objectName();

    s_view->setEditMode(TikzEditMode::ModePlaceEdge);
    click(node->anchor("south"));
    click(pt(1, 0));
    // the node itself is between its center and its anchors
    click(pt(-1.5, 0.5));
    key(Qt::Key_Enter);
    QCOMPARE(lastPath(), QString("(%1.south) -- (1cm, 0cm) -- (%1)").arg(name));
    QVERIFY(!node->isSelected());
}

void PathEditTest::testUndoWhileDrawing()
{
    auto node = s_doc->createNodeItem();
    s_view->setEditMode(TikzEditMode::ModePlaceEdge);
    click(node->pos());
    click(pt(2, -2));

    // deletes the node, therefore the path is canceled
    s_doc->undo();
    move(pt(1, -1));
    key(Qt::Key_Return);
    QCOMPARE(s_doc->pathItems().size(), s_pathCount);
    QVERIFY(s_view->editMode() == TikzEditMode::ModePlaceEdge);
}

void PathEditTest::testCloseWhileDrawing()
{
    // the document is closed with a preview or handles in the scene
    s_view->setEditMode(TikzEditMode::ModePlaceEdge);
    click(pt(0, 0));
    click(pt(2, -2));
    cleanup();

    init();
    createPath({{0, 0}, {3, 0}});
    click(pt(1, 0));
    cleanup();
}

void PathEditTest::testPointInPropertyBrowser()
{
    createPath({{0, 0}, {4, 0}, {4, -3}});
    auto nodeItem = s_doc->createNodeItem();
    auto node = nodeItem->node();
    nodeItem->setPos(tikz::Pos(-3, -3, tikz::Unit::Centimeter));
    nodeItem->style()->setMinimumWidth(2.0_cm);
    nodeItem->style()->setMinimumHeight(1.0_cm);
    nodeItem->style()->setOuterSep(0.0_cm);
    nodeItem->style()->setShape(tikz::Shape::ShapeRectangle);
    QVERIFY(s_doc->renameEntity(node->uid(), "server"));
    const auto path = [](const QString & end) {
        return "(0cm, 0cm) -- (4cm, 0cm) -- " + end;
    };

    PropertyBrowser browser;
    browser.setView(s_view.get());
    browser.show();
    auto tree = browser.findChild<QTreeWidget *>();
    QVERIFY(tree);
    click(pt(1, 0));

    // no point is active
    const auto items = tree->findItems("Point", Qt::MatchExactly);
    QCOMPARE(items.size(), 1);
    auto point = items.first();
    auto x = point->child(0);
    auto y = point->child(1);
    QCOMPARE(point->text(1), QString());
    QVERIFY(point->isDisabled());

    click(pt(4, -3));
    QCOMPARE(point->text(1), QString("(4cm, -3cm)"));
    QCOMPARE(x->text(1) + " " + y->text(1), QString("4cm -3cm"));
    QVERIFY(!point->isDisabled() && !x->isDisabled() && !y->isDisabled());

    // enter @p text in the value column of @p item
    auto type = [tree](QTreeWidgetItem * item, const QString & text) {
        tree->editItem(item, 1);
        auto editor = tree->findChild<QLineEdit *>();
        QVERIFY(editor);
        editor->selectAll();
        QTest::keyClicks(editor, text);
        QTest::keyClick(editor, Qt::Key_Return);
        QTRY_VERIFY(!tree->findChild<QLineEdit *>());
    };

    point->setExpanded(true);
    int steps = undoSteps();
    type(y, "-2cm");
    VERIFY_UNDO_REDO(steps, path("(4cm, -3cm)"), path("(4cm, -2cm)"));
    QCOMPARE(lastUndoStep(), QString("Move Point"));
    QCOMPARE(point->text(1), QString("(4cm, -2cm)"));

    // attach to a node: x and y are only shown
    steps = undoSteps();
    type(point, "(server.north east)");
    VERIFY_UNDO_REDO(steps, path("(4cm, -2cm)"), path("(server.north east)"));
    QCOMPARE(point->text(1), QString("(server.north east)"));
    QCOMPARE(x->text(1) + " " + y->text(1), QString("-2cm -2.5cm"));
    QVERIFY(!point->isDisabled() && x->isDisabled() && y->isDisabled());
    tree->editItem(x, 1);
    QVERIFY(!tree->findChild<QLineEdit *>());

    // x and y follow the node, and the name is updated
    nodeItem->setPos(tikz::Pos(-4, -3, tikz::Unit::Centimeter));
    QCOMPARE(x->text(1) + " " + y->text(1), QString("-3cm -2.5cm"));
    QVERIFY(s_doc->renameEntity(node->uid(), "client"));
    QCOMPARE(point->text(1), QString("(client.north east)"));

    // unknown nodes and anchors are rejected
    steps = undoSteps();
    for (const QString & text : {"server", "client.top", "(1cm, 2)a"}) {
        type(point, text);
        QCOMPARE(point->text(1), QString("(client.north east)"));
    }
    QCOMPARE(undoSteps(), steps);

    // without anchor, then detach again
    type(point, "client");
    QCOMPARE(lastPath(), path("(client)"));
    type(point, "1, -1");
    QCOMPARE(lastPath(), path("(1cm, -1cm)"));
    QVERIFY(!x->isDisabled() && !y->isDisabled());
}

void PathEditTest::testPropertyBrowser()
{
    createPath({{0, 0}, {4, 0}, {4, -3}});

    PropertyBrowser browser;
    browser.setView(s_view.get());
    browser.show();
    click(pt(1, 0));

    auto tree = browser.findChild<QTreeWidget *>();
    auto propertyBrowser = browser.findChild<QtTreePropertyBrowser *>();
    QVERIFY(tree && propertyBrowser);
    const auto property = [propertyBrowser](const QString & title) {
        for (auto property : propertyBrowser->properties()) {
            if (property->propertyName() == title) {
                return property;
            }
        }
        return static_cast<QtProperty *>(nullptr);
    };
    for (const QString & title : {"Closed Path", "Segment Type", "Bend Angle", "Out Angle", "In Angle", "Looseness"}) {
        QVERIFY2(property(title), qPrintable(title));
    }
    QCOMPARE(property("Segment Type")->valueText(), QString("Line"));
    QVERIFY(property("Segment Type")->isEnabled());
    QVERIFY(!property("Bend Angle")->isEnabled());

    // change the type
    auto enumManager = browser.findChild<QtEnumPropertyManager *>();
    auto doubleManager = browser.findChild<QtDoublePropertyManager *>();
    auto boolManager = browser.findChild<QtBoolPropertyManager *>();
    QVERIFY(enumManager && doubleManager && boolManager);
    enumManager->setValue(property("Segment Type"), int(tikz::SegmentType::BendCurve));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) to[bend left=0] (4cm, 0cm) -- (4cm, -3cm)"));
    QVERIFY(property("Bend Angle")->isEnabled());
    QVERIFY(property("Looseness")->isEnabled());
    QVERIFY(!property("Out Angle")->isEnabled());

    const int steps = undoSteps();
    doubleManager->setValue(property("Bend Angle"), 45);
    VERIFY_UNDO_REDO(steps, "(0cm, 0cm) to[bend left=0] (4cm, 0cm) -- (4cm, -3cm)",
                            "(0cm, 0cm) to[bend left=45] (4cm, 0cm) -- (4cm, -3cm)");
    QCOMPARE(doubleManager->value(property("Bend Angle")), 45.0);
    QCOMPARE(lastUndoStep(), QString("Change Bend Angle"));
    s_doc->undo();
    QCOMPARE(doubleManager->value(property("Bend Angle")), 0.0);
    s_doc->redo();
    doubleManager->setValue(property("Looseness"), 2);
    QCOMPARE(lastUndoStep(), QString("Change Looseness"));
    boolManager->setValue(property("Closed Path"), true);
    QCOMPARE(lastPath(), QString("(0cm, 0cm) to[bend left=45, looseness=2] (4cm, 0cm) -- (4cm, -3cm) -- cycle"));

    // show the values of another segment
    click(pt(4, -2));
    QCOMPARE(property("Segment Type")->valueText(), QString("Line"));
    QVERIFY(!property("Bend Angle")->isEnabled());
    enumManager->setValue(property("Segment Type"), int(tikz::SegmentType::InOutCurve));
    QCOMPARE(doubleManager->value(property("Out Angle")), -90.0);
    QCOMPARE(doubleManager->value(property("In Angle")), 90.0);
    doubleManager->setValue(property("In Angle"), 45);
    QCOMPARE(lastUndoStep(), QString("Change In Angle"));
    QCOMPARE(lastPath(), QString("(0cm, 0cm) to[bend left=45, looseness=2] (4cm, 0cm)"
                                 " to[out=-90, in=45] (4cm, -3cm) -- cycle"));

    // style properties still belong to the path
    const auto styleUid = s_doc->pathItems().last()->style()->uid();
    boolManager->setValue(property("Double Line"), true);
    QVERIFY(styleUid.entity<Style>()->doubleLine());
    QCOMPARE(lastUndoStep(), QString("Change Double Line"));

    // nodes have no segments
    browser.setItem(s_doc->nodeItems().first()->uid());
    QVERIFY(!property("Segment Type"));
}

void PathEditTest::testUndoOfSelectedPath()
{
    // undo deletes the selected path including its handles and properties
    PropertyBrowser browser;
    browser.setView(s_view.get());
    createPath({{0, 0}, {3, 0}});
    click(pt(1, 0));
    QVERIFY(s_doc->pathSelection()->path());
    while (s_doc->undoAvailable()) {
        s_doc->undo();
    }
    QCOMPARE(s_doc->pathItems().size(), 0);
    QVERIFY(!s_doc->pathSelection()->path());
    while (s_doc->redoAvailable()) {
        s_doc->redo();
    }
    QCOMPARE(lastPath(), QString("(0cm, 0cm) -- (3cm, 0cm)"));
    click(pt(1, 0));
    QCOMPARE(s_doc->pathSelection()->activeSegment(), 0);
}

// kate: indent-width 4; replace-tabs on;
