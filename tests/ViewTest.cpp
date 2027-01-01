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

#include "ViewTest.h"

#include <tikz/core/Node.h>
#include <tikz/core/PropertyManager.h>
#include <tikz/core/Style.h>
#include <tikz/ui/Document.h>
#include <tikz/ui/Editor.h>
#include <tikz/ui/NodeItem.h>
#include <tikz/ui/Renderer.h>
#include <tikz/ui/View.h>
#include <tikz/ui/ZoomController.h>

#include <QAbstractItemModel>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QQuickView>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWheelEvent>

#include <memory>

QTEST_MAIN(ViewTest)

using namespace tikz::core;
using namespace tikz::ui;

// current document and view
static std::unique_ptr<tikz::ui::Document> s_doc;
static std::unique_ptr<tikz::ui::View> s_view;
static Renderer * s_renderer = nullptr;

//
// helper functions. All positions are in cm.
//
static tikz::Pos cm(qreal x, qreal y)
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

static void press(const QPointF & scenePos)
{
    move(scenePos);
    QTest::mousePress(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
}

static void release(const QPointF & scenePos)
{
    QTest::mouseRelease(s_renderer->quickView(), Qt::LeftButton, Qt::NoModifier, toView(scenePos));
}

static void click(const QPointF & scenePos, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    move(scenePos);
    QTest::mouseClick(s_renderer->quickView(), Qt::LeftButton, modifiers, toView(scenePos));
}

static void drag(const QPointF & from, const QPointF & to)
{
    press(from);
    move((from + to) / 2.0);
    move(to);
    release(to);
}

static void wheel(const QPointF & viewPos, int delta, Qt::KeyboardModifiers modifiers)
{
    QWindow * window = s_renderer->quickView();
    QWheelEvent event(viewPos, window->mapToGlobal(viewPos), QPoint(), QPoint(0, delta),
                      Qt::NoButton, modifiers, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(window, &event);
}

/**
 * Create a green square with a size of 2cm x 2cm.
 */
static NodeItem * createNode(const tikz::Pos & pos)
{
    NodeItem * item = s_doc->createNodeItem();
    item->setPos(pos);
    Style * style = item->style();
    style->setMinimumWidth(tikz::Value(2, tikz::Unit::Centimeter));
    style->setMinimumHeight(tikz::Value(2, tikz::Unit::Centimeter));
    style->setPenColor(Qt::green);
    style->setFillColor(Qt::green);
    return item;
}

static int undoSteps()
{
    return s_doc->historyModel()->rowCount();
}

static bool isEqual(const QPointF & a, const QPointF & b, qreal maxDistance)
{
    if (QLineF(a, b).length() > maxDistance) {
        qWarning() << a << "differs from" << b;
        return false;
    }
    return true;
}

/**
 * Returns the bounding rect of all green pixels in pixels of the window.
 */
static QRectF greenRect()
{
    const QImage image = s_renderer->quickView()->grabWindow();
    QRect rect;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor color = image.pixelColor(x, y);
            if (color.green() > 200 && color.red() < 100 && color.blue() < 100) {
                rect |= QRect(x, y, 1, 1);
            }
        }
    }
    const qreal ratio = s_renderer->quickView()->devicePixelRatio();
    return QRectF(rect.x() / ratio, rect.y() / ratio, rect.width() / ratio, rect.height() / ratio);
}

void ViewTest::initTestCase()
{
    // do not depend on a graphics card, except if it is requested
    if (!qEnvironmentVariableIsSet("QSG_RHI_BACKEND")) {
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    }

    // load ../data/properties.json, which is relative to the current folder
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("ViewTest.cpp")).absolutePath()));
    QVERIFY(propertyManager().info("text").isValid());

    // LaTeX creates temporary files in the current folder
    static QTemporaryDir dir;
    QVERIFY(QDir::setCurrent(dir.path()));
}

void ViewTest::init()
{
    s_doc.reset(Editor::instance()->createDocument(nullptr));
    s_view.reset(s_doc->createView(nullptr));
    s_renderer = s_view->findChild<Renderer *>();
    QVERIFY(s_renderer);

    s_view->resize(800, 600);
    s_view->show();
    QVERIFY(QTest::qWaitForWindowExposed(s_view.get()));
    QVERIFY(QTest::qWaitForWindowExposed(s_renderer->quickView()));
}

void ViewTest::cleanup()
{
    s_view.reset();
    s_doc.reset();
}

void ViewTest::testRealSize()
{
    // 1 inch in the drawing is 1 inch on the screen
    const qreal inch = tikz::Value(1, tikz::Unit::Inch).toPoint();
    const QPointF size = s_renderer->mapFromScene({inch, -inch}) - s_renderer->mapFromScene({0, 0});
    QCOMPARE(size.x(), qreal(s_renderer->physicalDpiX()));
    QCOMPARE(size.y(), qreal(s_renderer->physicalDpiY()));

    // map back
    const QPointF pos = cm(1.5, -2.5);
    QVERIFY(isEqual(s_renderer->mapToScene(s_renderer->mapFromScene(pos)), pos, 1e-6));
}

void ViewTest::testImage()
{
    // the drawing in the window matches the mapping of the coordinates
    NodeItem * node = createNode(cm(3, -2));
    for (qreal zoom : {1.0, 2.0, 0.5}) {
        s_view->zoomController()->setZoom(zoom);
        s_renderer->centerOn(cm(3, -2));

        const qreal line = node->style()->lineWidth().toPoint() / 2 * s_renderer->pixelsPerPoint().x();
        const QRectF expected(s_renderer->mapFromScene(cm(2, -1)) + QPointF(-line, -line),
                              s_renderer->mapFromScene(cm(4, -3)) + QPointF(line, line));
        const QRectF actual = greenRect();
        QVERIFY(isEqual(actual.topLeft(), expected.topLeft(), 1.0));
        QVERIFY(isEqual(actual.bottomRight(), expected.bottomRight(), 1.0));
    }
}

void ViewTest::testZoom()
{
    // independent of the screen, the scene is larger than the view
    s_view->zoomController()->setZoom(2.0);
    const QPointF scale = s_renderer->pixelsPerPoint();

    // keeps the center
    s_renderer->centerOn(cm(1, 2));
    const QPointF center = s_renderer->mapFromScene(cm(1, 2));
    s_view->zoomController()->setZoom(4.0);
    QCOMPARE(s_renderer->pixelsPerPoint(), 2 * scale);
    QVERIFY(isEqual(s_renderer->mapFromScene(cm(1, 2)), center, 1.0));

    // keeps the position of the mouse
    const QPoint mousePos(200, 150);
    QTest::mouseMove(s_renderer->quickView(), mousePos);
    const QPointF scenePos = s_renderer->mapToScene(mousePos);
    wheel(mousePos, 120, Qt::ControlModifier);
    QTRY_VERIFY(s_renderer->pixelsPerPoint().x() > 2 * scale.x());
    QTest::qWait(200); // end of the animation
    QVERIFY(isEqual(s_renderer->mapFromScene(scenePos), mousePos, 2.0));

    // everything is visible: the scene is in the center, and there is nothing to scroll
    s_view->zoomController()->setZoom(0.1);
    QCOMPARE(s_renderer->horizontalScrollBar()->maximum(), s_renderer->horizontalScrollBar()->minimum());
    s_renderer->centerOn(cm(5, 5));
    const QRectF drawing = QRectF(s_renderer->viewport()->rect()).adjusted(16, 16, 0, 0);
    QCOMPARE(s_renderer->mapFromScene({0, 0}), drawing.center());
}

void ViewTest::testScroll()
{
    s_view->zoomController()->setZoom(2.0);
    const QPoint mousePos(400, 300);
    const QPointF origin = s_renderer->mapFromScene({0, 0});

    // wheel
    wheel(mousePos, 120, Qt::NoModifier);
    QVERIFY(s_renderer->mapFromScene({0, 0}).y() > origin.y());
    wheel(mousePos, -120, Qt::NoModifier);
    QCOMPARE(s_renderer->mapFromScene({0, 0}), origin);

    // middle mouse button
    QWindow * window = s_renderer->quickView();
    QTest::mousePress(window, Qt::MiddleButton, Qt::NoModifier, mousePos);
    QTest::mouseMove(window, mousePos + QPoint(10, 20));
    QTest::mouseMove(window, mousePos + QPoint(30, -40));
    QTest::mouseRelease(window, Qt::MiddleButton, Qt::NoModifier, mousePos + QPoint(30, -40));
    QVERIFY(isEqual(s_renderer->mapFromScene({0, 0}), origin + QPointF(30, -40), 1.0));

    // afterwards, the mouse does not scroll anymore
    QTest::mouseMove(window, mousePos);
    QVERIFY(isEqual(s_renderer->mapFromScene({0, 0}), origin + QPointF(30, -40), 1.0));
}

void ViewTest::testResize()
{
    s_view->zoomController()->setZoom(2.0);
    s_renderer->centerOn(cm(2, 1));
    for (const QSize & size : {QSize(500, 401), QSize(801, 600), QSize(651, 500)}) {
        s_view->resize(size);
        QTRY_COMPARE(s_renderer->width(), size.width());
        const QRectF drawing = QRectF(s_renderer->viewport()->rect()).adjusted(16, 16, 0, 0);
        QVERIFY(isEqual(s_renderer->mapFromScene(cm(2, 1)), drawing.center(), 2.0));
    }
}

void ViewTest::testSelect()
{
    NodeItem * a = createNode(cm(-3, -2));
    NodeItem * b = createNode(cm(3, -2));

    click(cm(-3.5, -2.5));
    QVERIFY(a->isSelected() && !b->isSelected());
    click(cm(3.5, -2.5));
    QVERIFY(!a->isSelected() && b->isSelected());
    click(cm(-3.5, -2.5), Qt::ControlModifier);
    QVERIFY(a->isSelected() && b->isSelected());
    click(cm(-3.5, -2.5), Qt::ControlModifier);
    QVERIFY(!a->isSelected() && b->isSelected());
    click(cm(0, -4));
    QVERIFY(!a->isSelected() && !b->isSelected());
}

void ViewTest::testMoveNode()
{
    NodeItem * node = createNode(cm(0, -2));
    const int steps = undoSteps();

    // a click does not move the node
    click(cm(0.5, -1.5));
    QCOMPARE(undoSteps(), steps);

    // moving is one undo step
    drag(cm(0.5, -1.5), cm(2.5, 0.5));
    QVERIFY(isEqual(node->pos(), cm(2, 0), 1.5));
    QCOMPARE(undoSteps(), steps + 1);
    s_doc->undo();
    QVERIFY(isEqual(node->pos(), cm(0, -2), 1e-6));
    s_doc->redo();
    QVERIFY(isEqual(node->pos(), cm(2, 0), 1.5));
}

void ViewTest::testMoveSeveralNodes()
{
    NodeItem * a = createNode(cm(-3, -2));
    NodeItem * b = createNode(cm(3, -2));
    const int steps = undoSteps();

    click(cm(-3.5, -2.5));
    click(cm(3.5, -2.5), Qt::ControlModifier);
    drag(cm(3.5, -2.5), cm(4.5, -3.5));
    QVERIFY(isEqual(a->pos(), cm(-2, -3), 1.5));
    QVERIFY(isEqual(b->pos(), cm(4, -3), 1.5));
    QVERIFY(a->isSelected() && b->isSelected());

    QCOMPARE(undoSteps(), steps + 1);
    s_doc->undo();
    QVERIFY(isEqual(a->pos(), cm(-3, -2), 1e-6));
    QVERIFY(isEqual(b->pos(), cm(3, -2), 1e-6));
}

void ViewTest::testCancelMoveNode()
{
    NodeItem * node = createNode(cm(0, -2));
    const int steps = undoSteps();

    press(cm(0.5, -1.5));
    move(cm(1, -1));
    move(cm(2, 0));
    QVERIFY(node->node()->pos() != cm(0, -2));
    QTest::keyClick(s_renderer->quickView(), Qt::Key_Escape);
    QVERIFY(isEqual(node->pos(), cm(0, -2), 1e-6));

    // the mouse is ignored until the button is released
    move(cm(3, 1));
    release(cm(3, 1));
    QVERIFY(isEqual(node->pos(), cm(0, -2), 1e-6));
    QCOMPARE(undoSteps(), steps);

    // afterwards, moving works again
    drag(cm(0.5, -1.5), cm(1.5, -1.5));
    QVERIFY(isEqual(node->pos(), cm(1, -2), 1.5));
    QCOMPARE(undoSteps(), steps + 1);
}

void ViewTest::testDeleteWhileMoving()
{
    NodeItem * node = createNode(cm(0, -2));
    const int count = s_doc->nodeItems().size();

    // Del is ignored while moving the node
    click(cm(0.5, -1.5));
    press(cm(0.5, -1.5));
    move(cm(2, 0));
    QTest::keyClick(s_renderer->quickView(), Qt::Key_Delete);
    QCOMPARE(s_doc->nodeItems().size(), count);
    release(cm(2, 0));

    QVERIFY(node->isSelected());
    QTest::keyClick(s_renderer->quickView(), Qt::Key_Delete);
    QCOMPARE(s_doc->nodeItems().size(), count - 1);
}

void ViewTest::testUndoDeleteKeepsOrder()
{
    // the red node covers the left half of the green node
    NodeItem * green = createNode(cm(3, -2));
    const tikz::core::Uid greenUid = green->uid();
    NodeItem * red = createNode(cm(2, -2));
    red->style()->setPenColor(Qt::red);
    red->style()->setFillColor(Qt::red);
    s_renderer->centerOn(cm(3, -2));
    const QRectF visible = greenRect();

    auto uids = []() {
        QVector<tikz::core::Uid> list;
        for (NodeItem * node : s_doc->nodeItems()) {
            list.append(node->uid());
        }
        return list;
    };
    const auto order = uids();

    click(cm(3.5, -2));
    QVERIFY(green->isSelected());
    QTest::keyClick(s_renderer->quickView(), Qt::Key_Delete);
    QCOMPARE(s_doc->nodeItems().size(), order.size() - 1);
    s_doc->undo();

    // the red node is still on top, also for the mouse
    QCOMPARE(uids(), order);
    QCOMPARE(greenRect(), visible);
    click(cm(2.5, -2));
    QVERIFY(red->isSelected());
    QVERIFY(!s_doc->nodeItems()[order.indexOf(greenUid)]->isSelected());
}

void ViewTest::testMoveHandle()
{
    NodeItem * node = createNode(cm(0, -2));
    const int steps = undoSteps();

    // the handle in the center snaps to the grid
    click(cm(0.5, -1.5));
    drag(cm(0, -2), cm(2.03, -0.97));
    QVERIFY(isEqual(node->pos(), cm(2, -1), 1e-3));
    QCOMPARE(undoSteps(), steps + 1);
}

void ViewTest::testResizeNode()
{
    NodeItem * node = createNode(cm(0, -2));
    const int steps = undoSteps();

    // the size changes at both sides
    click(cm(0.5, -1.5));
    drag(cm(1, -3), cm(2, -3.5));
    QCOMPARE(node->style()->minimumWidth(), tikz::Value(4, tikz::Unit::Centimeter));
    QCOMPARE(node->style()->minimumHeight(), tikz::Value(3, tikz::Unit::Centimeter));
    QVERIFY(isEqual(node->pos(), cm(0, -2), 1e-6));

    QCOMPARE(undoSteps(), steps + 1);
    s_doc->undo();
    QCOMPARE(node->style()->minimumWidth(), tikz::Value(2, tikz::Unit::Centimeter));
    QCOMPARE(node->style()->minimumHeight(), tikz::Value(2, tikz::Unit::Centimeter));
}

void ViewTest::testRotateNode()
{
    NodeItem * node = createNode(cm(0, -2));
    const int steps = undoSteps();

    // the handle is 5mm below the node
    click(cm(0.5, -1.5));
    drag(cm(0, -3.5), cm(1.5, -2));
    QCOMPARE(node->style()->rotation(), 90.0);
    QCOMPARE(undoSteps(), steps + 1);

    // now, the handle is at the right side, and rotates counterclockwise
    drag(cm(1.5, -2), cm(1.5, -0.5));
    QCOMPARE(node->style()->rotation(), 135.0);
}

void ViewTest::testSetText()
{
    NodeItem * node = createNode(cm(0, -2));
    click(cm(0.5, -1.5));
    const int steps = s_doc->historyModel()->rowCount();

    // T opens a dialog, which blocks until it is closed
    QTimer::singleShot(100, s_view.get(), []() {
        auto dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->setTextValue("server");
        dialog->accept();
    });
    QTest::keyClick(s_renderer->quickView(), Qt::Key_T);
    QCOMPARE(node->node()->text(), QString("server"));

    auto history = s_doc->historyModel();
    QCOMPARE(history->rowCount(), steps + 1);
    QCOMPARE(history->index(steps, 0).data().toString(), QString("Change Text"));
}

// kate: indent-width 4; replace-tabs on;
