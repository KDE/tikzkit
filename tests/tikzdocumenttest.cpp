#include "tikzdocumenttest.h"

#include <QtTest/QTest>
#include <QAbstractItemModel>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QQuickWindow>
#include <QToolTip>
#include <QTreeWidget>
#include <QtTreePropertyBrowser>
#include <QUndoStack>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>

#include <tikz/ui/Editor.h>
#include <tikz/ui/Document.h>
#include <tikz/ui/NodeItem.h>
#include <tikz/ui/PathItem.h>
#include <tikz/ui/PropertyBrowser.h>

QTEST_MAIN(TikzDocumentTest)

void TikzDocumentTest::initTestCase()
{
    // do not depend on a graphics card
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    // ../data/properties.json is loaded relative to the current directory
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("tikzdocumenttest.cpp")).absolutePath()));
}

void TikzDocumentTest::cleanupTestCase()
{
}

void TikzDocumentTest::documentTest()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);

    tikz::ui::NodeItem * node = doc->createNodeItem();

    Q_ASSERT(node != nullptr);

//     tikz::core::Node * node = doc.createNode();
}

void TikzDocumentTest::testRenameInPropertyBrowser()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);
    auto node = doc->createNodeItem()->node();
    auto other = doc->createNodeItem()->node();
    QCOMPARE(node->objectName(), QString("n1"));
    QCOMPARE(other->objectName(), QString("n2"));
    const QString styleName = node->style()->objectName();

    tikz::ui::PropertyBrowser browser;
    browser.setItem(node->uid());
    browser.show();

    auto tree = browser.findChild<QTreeWidget *>();
    QVERIFY(tree);
    const auto items = tree->findItems("Name", Qt::MatchExactly);
    QCOMPARE(items.size(), 1);
    auto item = items.first();
    QCOMPARE(item->text(1), QString("n1"));

    auto type = [&](const QString & text) {
        tree->editItem(item, 1);
        auto editor = tree->findChild<QLineEdit *>();
        QVERIFY(editor);
        editor->selectAll();
        QTest::keyClicks(editor, text);
        QCOMPARE(editor->text(), text);
        QTest::keyClick(editor, Qt::Key_Return);
        QTRY_VERIFY(!tree->findChild<QLineEdit *>());
    };

    // starts with the name of the other node, which is fine while typing
    type("n2nd");
    QCOMPARE(node->objectName(), QString("n2nd"));
    QCOMPARE(item->text(1), QString("n2nd"));
    // the name of the style is not affected
    QCOMPARE(node->style()->objectName(), styleName);

    // rejected names: the old name is shown again
    for (const QString & name : {"n2", "a.b"}) {
        type(name);
        QCOMPARE(node->objectName(), QString("n2nd"));
        QCOMPARE(item->text(1), QString("n2nd"));
        QTRY_VERIFY(QToolTip::text().contains("name"));
        QVERIFY(QToolTip::isVisible());
        QToolTip::hideText();
    }

    // a single undo step for the whole name
    doc->undo();
    QCOMPARE(node->objectName(), QString("n1"));

    // the document has no name
    browser.setItem(doc->uid());
    QVERIFY(tree->findItems("Name", Qt::MatchExactly).isEmpty());
}

void TikzDocumentTest::testPosition()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);
    auto other = doc->createNodeItem()->node();
    auto node = doc->createNodeItem()->node();
    QCOMPARE(other->objectName(), QString("n1"));
    node->setPos(tikz::Pos(3, 2, tikz::Unit::Centimeter));

    tikz::ui::PropertyBrowser browser;
    browser.setItem(node->uid());
    browser.show();
    auto tree = browser.findChild<QTreeWidget *>();
    QVERIFY(tree);
    auto position = [tree]() {
        return tree->findItems("Position", Qt::MatchExactly).value(0);
    };
    QVERIFY(position());
    QCOMPARE(position()->childCount(), 2);
    QCOMPARE(position()->child(0)->text(0), QString("x"));
    QCOMPARE(position()->child(1)->text(0), QString("y"));
    QVERIFY(!position()->isExpanded());
    position()->setExpanded(true);

    auto shown = [&]() {
        return position()->text(1) + " " + position()->child(0)->text(1) + " " + position()->child(1)->text(1);
    };
    QCOMPARE(shown(), QString("(3cm, 2cm) 3cm 2cm"));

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

    // each change is one undo step
    const int steps = doc->historyModel()->rowCount();
    type(position()->child(0), "4.5cm");
    QCOMPARE(shown(), QString("(4.5cm, 2cm) 4.5cm 2cm"));
    type(position()->child(1), "-30mm");
    QCOMPARE(shown(), QString("(4.5cm, -30mm) 4.5cm -30mm"));
    type(position(), "(1, -2.25cm)");
    QCOMPARE(shown(), QString("(1cm, -2.25cm) 1cm -2.25cm"));
    QCOMPARE(node->pos(), tikz::Pos(1, -2.25, tikz::Unit::Centimeter));
    QCOMPARE(doc->historyModel()->rowCount(), steps + 3);
    QCOMPARE(doc->historyModel()->index(steps, 0).data().toString(), QString("Move Node"));

    doc->undo();
    QCOMPARE(shown(), QString("(4.5cm, -30mm) 4.5cm -30mm"));
    doc->undo();
    doc->undo();
    QCOMPARE(shown(), QString("(3cm, 2cm) 3cm 2cm"));
    doc->redo();
    QCOMPARE(shown(), QString("(4.5cm, 2cm) 4.5cm 2cm"));

    // rejected: the old position is shown again. A node cannot be attached to a node.
    for (const QString & text : {"(3cm, 2xy)", "n1", "foo"}) {
        QToolTip::hideText();
        type(position(), text);
        QCOMPARE(shown(), QString("(4.5cm, 2cm) 4.5cm 2cm"));
        QCOMPARE(node->pos(), tikz::Pos(4.5, 2, tikz::Unit::Centimeter));
        QTRY_VERIFY(QToolTip::isVisible());
    }
    QVERIFY(doc->redoAvailable());

    // moved somewhere else, e.g. with the mouse
    node->setPos(tikz::Pos(7, 8, tikz::Unit::Millimeter));
    QCOMPARE(shown(), QString("(7mm, 8mm) 7mm 8mm"));

    // stays expanded for the next node, the document has no position
    browser.setItem(other->uid());
    QVERIFY(position()->isExpanded());
    browser.setItem(doc->uid());
    QVERIFY(!position());
    browser.setItem(node->uid());
    QVERIFY(position()->isExpanded());
    doc->deleteNodeItem(doc->nodeItems().last());
}

void TikzDocumentTest::testPropertyBrowserUndoRedo()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);
    auto node = doc->createNodeItem()->node();
    const auto uid = node->uid();

    tikz::ui::PropertyBrowser browser;
    browser.setItem(uid);
    auto tree = browser.findChild<QTreeWidget *>();
    QVERIFY(tree);

    auto item = [tree](const QString & title) {
        const auto items = tree->findItems(title, Qt::MatchExactly);
        return items.size() == 1 ? items.first() : nullptr;
    };
    QVERIFY(item("Name"));
    QVERIFY(item("Line Width"));
    const QString oldWidth = item("Line Width")->text(1);

    // whether a property is marked as modified, i.e. shown in bold
    auto propertyBrowser = browser.findChild<QtTreePropertyBrowser *>();
    QVERIFY(propertyBrowser);
    auto isModified = [propertyBrowser](const QString & title) {
        for (auto property : propertyBrowser->properties()) {
            if (property->propertyName() == title) {
                return property->isModified();
            }
        }
        return false;
    };
    QVERIFY(!isModified("Line Width"));

    // name
    QVERIFY(doc->renameEntity(uid, "server"));
    QCOMPARE(item("Name")->text(1), QString("server"));
    doc->undo();
    QCOMPARE(item("Name")->text(1), QString("n1"));
    // showing the values must not add undo items, i.e. redo is still possible
    QVERIFY(doc->redoAvailable());
    doc->redo();
    QCOMPARE(item("Name")->text(1), QString("server"));

    // style property, including whether it is marked as modified
    node->style()->setLineWidth(tikz::Value(3, tikz::Unit::Point));
    QVERIFY(item("Line Width")->text(1) != oldWidth);
    QVERIFY(isModified("Line Width"));
    const QString newWidth = item("Line Width")->text(1);
    doc->undo();
    QCOMPARE(item("Line Width")->text(1), oldWidth);
    QVERIFY(!isModified("Line Width"));
    QVERIFY(doc->redoAvailable());
    doc->redo();
    QCOMPARE(item("Line Width")->text(1), newWidth);

    // the text opacity shows the fill opacity, unless it is set
    QVERIFY(item("Text Opacity"));
    node->style()->setFillOpacity(0.4);
    QCOMPARE(item("Text Opacity")->text(1), item("Fill Opacity")->text(1));
    QVERIFY(!isModified("Text Opacity"));
    node->style()->setTextOpacity(1.0);
    QVERIFY(item("Text Opacity")->text(1) != item("Fill Opacity")->text(1));
    QVERIFY(isModified("Text Opacity"));
    node->style()->unsetTextOpacity();
    node->style()->unsetFillOpacity();

    // undo and redo delete and recreate the node
    while (doc->undoAvailable()) {
        doc->undo();
    }
    QVERIFY(!doc->entity(uid));
    while (doc->redoAvailable()) {
        doc->redo();
    }
    QVERIFY(doc->entity(uid));
    QCOMPARE(item("Name")->text(1), QString("server"));
    QCOMPARE(item("Line Width")->text(1), newWidth);

    // deleting the document while its node is still shown
    delete doc;
}

void TikzDocumentTest::testPropertyBrowserDelete()
{
    // the property browser shows a path, while the path and its style are deleted
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);
    const auto uid = doc->createPathItem()->uid();

    tikz::ui::PropertyBrowser browser;
    browser.setItem(uid);
    doc->deletePathItem(doc->pathItems().first());
    QVERIFY(doc->entities().isEmpty());
    doc->undo();
    QCOMPARE(doc->entities().size(), 2);
    QCOMPARE(doc->pathItems().size(), 1);
    doc->redo();
    QVERIFY(doc->entities().isEmpty());
    delete doc;
}

void TikzDocumentTest::testChangeShape()
{
    std::unique_ptr<tikz::ui::Document> doc(tikz::ui::Editor::instance()->createDocument(nullptr));
    auto node = doc->createNodeItem();
    node->style()->setMinimumWidth(4.0_cm);
    node->style()->setMinimumHeight(2.0_cm);

    // a circle is as high as wide
    const qreal outerSep = node->style()->outerSep().toPoint();
    node->style()->setShape(tikz::Shape::ShapeEllipse);
    QCOMPARE(node->anchor("north").y().toPoint(), (1.0_cm).toPoint() + outerSep);
    node->style()->setShape(tikz::Shape::ShapeCircle);
    QCOMPARE(node->anchor("north").y().toPoint(), (2.0_cm).toPoint() + outerSep);
    node->style()->setShape(tikz::Shape::ShapeEllipse);
    QCOMPARE(node->anchor("north").y().toPoint(), (1.0_cm).toPoint() + outerSep);
}

// kate: indent-width 4; replace-tabs on;
