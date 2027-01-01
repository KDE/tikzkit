#include "documenttest.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QUndoStack>
#include <QUrl>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/MetaPos.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/Transaction.h>
#include <tikz/core/UndoSetProperty.h>

QTEST_MAIN(DocumentTest)

void DocumentTest::initTestCase()
{
    // ../data/properties.json is loaded relative to the current directory
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("documenttest.cpp")).absolutePath()));
}

void DocumentTest::cleanupTestCase()
{
}

void DocumentTest::documentTest()
{
#if 0
    tikz::core::Document doc;

    QCOMPARE(doc.toJson(), QByteArray("[  ]"));

    tikz::core::Node * node = doc.createNode();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 } ]"));

    node = doc.createNode();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 } ]"));

    doc.undoManager()->undo();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 } ]"));

    doc.undoManager()->redo();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 } ]"));

    tikz::PathType * path = doc.createPath();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 }, { \"edge\" : 3 } ]"));

    edge->setStartNode(doc.nodeFromId(1));
    edge->setEndNode(doc.nodeFromId(2));
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 }, { \"edge\" : 3 } ]"));

    node = doc.nodeFromId(1);
    doc.deleteNode(node);
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 2 }, { \"edge\" : 3 } ]"));

    QVERIFY(edge->startNode() == 0);
    QCOMPARE(edge->endNode(), doc.nodeFromId(2));

    doc.undoManager()->undo();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 2 }, { \"node\" : 1 }, { \"edge\" : 3 } ]"));

    QCOMPARE(edge->startNode(), doc.nodeFromId(1));
    QCOMPARE(edge->endNode(), doc.nodeFromId(2));
#endif
}

void DocumentTest::testLoadEmptyDocument()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("empty.tikzkit"));

    tikz::core::Document doc;
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QVERIFY(loaded.entities().isEmpty());
}

void DocumentTest::testLoadWithoutPaths()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("nodes.tikzkit"));

    tikz::core::Document doc;
    auto node = doc.createNode();
    node->setPos(tikz::Pos(1, 2, tikz::Unit::Centimeter));
    node->setText("text");
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(loaded.entities().size(), doc.entities().size());
    QCOMPARE(loaded.nodes().size(), 1);
    QVERIFY(loaded.paths().isEmpty());

    auto loadedNode = loaded.nodes().first().entity<tikz::core::Node>();
    QVERIFY(loadedNode);
    QCOMPARE(loadedNode->uid().id(), node->uid().id());
    QCOMPARE(loadedNode->styleUid().id(), node->styleUid().id());
    QCOMPARE(loadedNode->pos(), node->pos());
    QCOMPARE(loadedNode->text(), node->text());
}

void DocumentTest::testCreateEntityAfterLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("document.tikzkit"));

    tikz::core::Document doc;
    doc.createNode();
    doc.createNode();
    doc.createPath();
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    const auto loadedUids = loaded.entities();
    QCOMPARE(loadedUids.size(), doc.entities().size());

    // new entities must not reuse the uid of any loaded entity
    auto node = loaded.createNode();
    QVERIFY(node);
    QVERIFY(!loadedUids.contains(node->uid()));
    QVERIFY(!loadedUids.contains(node->styleUid()));
    QCOMPARE(loaded.entities().size(), loadedUids.size() + 2);
}

void DocumentTest::testEntityOrderAfterLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("order.tikzkit"));

    tikz::core::Document doc;
    QVector<qint64> nodeIds;
    QVector<qint64> pathIds;
    for (int i = 0; i < 20; ++i) {
        auto node = doc.createNode();
        node->setText(QString("text %1").arg(i));
        nodeIds.append(node->uid().id());
        pathIds.append(doc.createPath()->uid().id());
    }
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));

    auto toIds = [](const QVector<tikz::core::Uid> & uids) {
        QVector<qint64> ids;
        for (const auto & uid : uids) {
            ids.append(uid.id());
        }
        return ids;
    };
    QCOMPARE(toIds(doc.nodes()), nodeIds);
    QCOMPARE(toIds(doc.paths()), pathIds);
    QCOMPARE(toIds(loaded.nodes()), nodeIds);
    QCOMPARE(toIds(loaded.paths()), pathIds);
    QCOMPARE(loaded.tikzCode(), doc.tikzCode());
}

void DocumentTest::testTikzCodeNodeNames()
{
    tikz::core::Document doc;
    auto a = doc.createNode();
    auto b = doc.createNode();
    auto c = doc.createNode();
    a->setText("a");
    b->setText("b");
    c->setText("c");

    auto edge = doc.createPath();
    tikz::core::PathData data(&doc);
    data.start.setNode(b);
    tikz::core::MetaPos end(&doc);
    end.setNode(c);
    end.setAnchor("north east");
    data.segments.push_back(tikz::core::LineSegment{end});
    edge->setData(data);

    // by default, nodes are named n1, n2, n3, ..., independent of their Uid
    QString code = doc.tikzCode();
    QVERIFY(code.contains("(n1) at (0pt, 0pt) {a};"));
    QVERIFY(code.contains("(n2) at (0pt, 0pt) {b};"));
    QVERIFY(code.contains("(n3) at (0pt, 0pt) {c};"));
    QVERIFY(code.contains("(n2) -- (n3.north east);"));

    // coordinates that do not refer to a node are not affected
    tikz::core::PathData coordinateData = data;
    coordinateData.start.setPos(tikz::Pos(1, 2, tikz::Unit::Centimeter));
    edge->setData(coordinateData);
    QVERIFY(doc.tikzCode().contains("(1cm, 2cm) -- (n3.north east);"));
    edge->setData(data);

    // deleting a node does not rename other nodes
    const auto uid = a->uid();
    doc.deleteEntity(a);
    code = doc.tikzCode();
    QVERIFY(!code.contains("(n1)"));
    QVERIFY(code.contains("(n2) at (0pt, 0pt) {b};"));
    QVERIFY(code.contains("(n3) at (0pt, 0pt) {c};"));
    QVERIFY(code.contains("(n2) -- (n3.north east);"));

    // undo restores the name
    doc.undo();
    QCOMPARE(uid.entity<tikz::core::Node>()->objectName(), QString("n1"));

    // a new node gets the first free name
    doc.deleteEntity(b);
    QCOMPARE(doc.createNode()->objectName(), QString("n2"));
    QCOMPARE(doc.createNode()->objectName(), QString("n4"));

    // changing the name updates the document
    QSignalSpy spy(&doc, &tikz::core::Document::changed);
    c->setObjectName("server");
    QVERIFY(spy.count() > 0);
    QVERIFY(doc.tikzCode().contains("(server) at (0pt, 0pt) {c};"));
    QVERIFY(doc.tikzCode().contains("(server.north east);"));
}

void DocumentTest::testNodeNamesAfterLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("names.tikzkit"));

    // nodes "n2", "n3" and "server"
    tikz::core::Document doc;
    auto first = doc.createNode();
    doc.createNode();
    doc.createNode();
    doc.createNode()->setObjectName("server");
    doc.deleteEntity(first);
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QStringList names;
    for (const auto & uid : loaded.nodes()) {
        names.append(uid.entity()->objectName());
    }
    QCOMPARE(names, QStringList({"n2", "n3", "server"}));
}

void DocumentTest::testRenameEntity()
{
    tikz::core::Document doc;
    auto a = doc.createNode();
    auto b = doc.createNode();
    auto path = doc.createPath();
    QString error;

    // valid names, with undo and redo
    QVERIFY(doc.renameEntity(a->uid(), " web server_1-a ", &error));
    QVERIFY(error.isEmpty());
    QCOMPARE(a->objectName(), QString("web server_1-a"));
    QVERIFY(doc.tikzCode().contains("(web server_1-a) at"));
    doc.undo();
    QCOMPARE(a->objectName(), QString("n1"));
    doc.redo();
    QCOMPARE(a->objectName(), QString("web server_1-a"));

    // empty, duplicate and invalid names are rejected
    for (const QString & name : {"", "  ", "n2", "a.b", "a,b", "a:b", "(a", "a)", "a|b", "a{", "a%", "a\\b", "a\nb"}) {
        error.clear();
        QVERIFY2(!doc.renameEntity(a->uid(), name, &error), qPrintable(name));
        QVERIFY(!error.isEmpty());
        QCOMPARE(a->objectName(), QString("web server_1-a"));
    }

    // rejected names do not add undo items
    doc.undo();
    QCOMPARE(a->objectName(), QString("n1"));

    // keeping the name is fine, and does not add an undo item
    QVERIFY(doc.redoAvailable());
    QVERIFY(doc.renameEntity(a->uid(), "n1"));
    QVERIFY(doc.redoAvailable());

    // names are only unique per entity type, and only nodes need a name
    QVERIFY(doc.renameEntity(path->uid(), b->objectName()));
    QVERIFY(doc.renameEntity(path->uid(), ""));
    QVERIFY(path->objectName().isEmpty());

    // the document has no name
    QVERIFY(!doc.renameEntity(doc.uid(), "document"));
}

void DocumentTest::testTextOpacity()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("opacity.tikzkit"));

    tikz::core::Document doc;
    auto style = doc.createNode()->style();
    QCOMPARE(style->textOpacity(), 1.0);

    // by default, the text uses the fill opacity
    style->setFillOpacity(0.4);
    QCOMPARE(style->textOpacity(), 0.4);
    QVERIFY(!style->textOpacitySet());
    QVERIFY(!doc.tikzCode().contains("text opacity"));

    // the text opacity of the document has precedence over the fill opacity of the node
    doc.style()->setTextOpacity(0.2);
    QCOMPARE(style->textOpacity(), 0.2);

    // the own text opacity has precedence over everything else
    doc.addUndoItem(new tikz::core::UndoSetProperty(style->uid(), "textOpacity", 0.7));
    QCOMPARE(style->textOpacity(), 0.7);
    QVERIFY(doc.tikzCode().contains("text opacity=0.7"));
    doc.undo();
    QCOMPARE(style->textOpacity(), 0.2);
    QVERIFY(!style->textOpacitySet());
    doc.redo();
    QCOMPARE(style->textOpacity(), 0.7);

    // load and save
    QVERIFY(doc.saveAs(url));
    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(loaded.style()->textOpacity(), 0.2);
    QCOMPARE(loaded.nodes().first().entity<tikz::core::Node>()->style()->textOpacity(), 0.7);

    style->unsetTextOpacity();
    doc.style()->unsetTextOpacity();
    QCOMPARE(style->textOpacity(), 0.4);
}

void DocumentTest::testSingleUndoItem()
{
    // a change without a Transaction is a complete undo step as well
    tikz::core::Document doc;
    auto node = doc.createNode();
    node->setPos(tikz::Pos(1, 1));
    doc.undo();
    QVERIFY(doc.redoAvailable());

    // changed() is emitted once, after the undo step was added
    int changedCount = 0;
    connect(&doc, &tikz::core::ConfigObject::changed, &doc, [&]() {
        ++changedCount;
        QCOMPARE(doc.historyModel()->rowCount(), 2);
        QVERIFY(!doc.redoAvailable());
    });
    node->setPos(tikz::Pos(2, 2));
    QCOMPARE(changedCount, 1);
    disconnect(&doc, &tikz::core::ConfigObject::changed, &doc, nullptr);

    // the undo step is called like its undo item
    auto name = [&doc](int row) {
        return doc.historyModel()->index(row, 0).data().toString();
    };
    QCOMPARE(name(0), QString("Create Node"));
    QCOMPARE(name(1), QString("Move Node"));

    QVERIFY(doc.renameEntity(node->uid(), "foo"));
    QCOMPARE(name(2), QString("Rename"));

    // the name of a Transaction has precedence
    {
        tikz::core::Transaction transaction(&doc, "Align Node");
        node->setPos(tikz::Pos(3, 3));
    }
    QCOMPARE(name(3), QString("Align Node"));
    QCOMPARE(doc.historyModel()->rowCount(), 4);
}

void DocumentTest::testSettersCreateUndoItems()
{
    tikz::core::Document doc;
    auto node = doc.createNode();
    auto path = doc.createPath();
    auto style = doc.createEntity<tikz::core::Style>(tikz::EntityType::Style);
    const auto nodeStyle = node->styleUid();
    const auto pathStyle = path->styleUid();
    QCOMPARE(doc.historyModel()->rowCount(), 3);

    QSignalSpy spy(&doc, &tikz::core::Document::changed);

    // setting the same value again changes nothing
    node->setText("a");
    node->setText("a");
    QCOMPARE(doc.historyModel()->rowCount(), 4);
    QCOMPARE(spy.count(), 1);

    node->setStyle(style->uid());
    node->setStyle(style->uid());
    QCOMPARE(doc.historyModel()->rowCount(), 5);
    QCOMPARE(spy.count(), 2);

    path->setStyle(style->uid());
    path->setStyle(style->uid());
    QCOMPARE(doc.historyModel()->rowCount(), 6);
    QCOMPARE(spy.count(), 3);

    // without a style, the node has its own default style
    node->setStyle(tikz::core::Uid());
    QVERIFY(!node->styleUid().isValid());
    QVERIFY(node->style());
    QVERIFY(node->style() != style);
    QCOMPARE(doc.historyModel()->rowCount(), 7);

    // undo
    doc.undo();
    QCOMPARE(node->style(), style);
    doc.undo();
    QCOMPARE(path->styleUid(), pathStyle);
    doc.undo();
    QCOMPARE(node->styleUid(), nodeStyle);
    doc.undo();
    QCOMPARE(node->text(), QString());

    // redo
    doc.redo();
    QCOMPARE(node->text(), QString("a"));
    doc.redo();
    QCOMPARE(node->style(), style);
    doc.redo();
    QCOMPARE(path->style(), style);
    QCOMPARE(doc.historyModel()->rowCount(), 7);
}

void DocumentTest::testLoadCreatesNoUndoItems()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("undo.tikzkit"));

    tikz::core::Document doc;
    auto node = doc.createNode();
    node->setText("a");
    node->setPos(tikz::Pos(1, 2));
    doc.createPath();
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(loaded.tikzCode(), doc.tikzCode());
    QCOMPARE(loaded.historyModel()->rowCount(), 0);
    QVERIFY(!loaded.isModified());

    // restoring a deleted node does not create undo items either
    const auto uid = loaded.nodes().first();
    loaded.deleteEntity(uid.entity());
    loaded.undo();
    QCOMPARE(uid.entity<tikz::core::Node>()->text(), QString("a"));
    QCOMPARE(uid.entity<tikz::core::Node>()->pos(), tikz::Pos(1, 2));
    QCOMPARE(loaded.historyModel()->rowCount(), 1);
    QVERIFY(!loaded.isModified());
}

void DocumentTest::testUndoInTransaction()
{
    tikz::core::Document doc;
    auto node = doc.createNode();
    node->setPos(tikz::Pos(1, 1));
    node->setPos(tikz::Pos(2, 2));
    doc.undo();
    QVERIFY(doc.redoAvailable());

    // undo and redo do nothing, e.g. while dragging a node with the mouse
    doc.beginTransaction("Move Node");
    doc.undo();
    QCOMPARE(node->pos(), tikz::Pos(1, 1));
    doc.redo();
    QCOMPARE(node->pos(), tikz::Pos(1, 1));
    node->setPos(tikz::Pos(3, 3));
    doc.undo();
    QCOMPARE(node->pos(), tikz::Pos(3, 3));
    doc.finishTransaction();

    // afterwards, both work again
    QCOMPARE(doc.historyModel()->rowCount(), 3);
    doc.undo();
    QCOMPARE(node->pos(), tikz::Pos(1, 1));
    doc.undo();
    QCOMPARE(node->pos(), tikz::Pos(0, 0));
    doc.redo();
    doc.redo();
    QCOMPARE(node->pos(), tikz::Pos(3, 3));
}

void DocumentTest::testCancelTransaction()
{
    tikz::core::Document doc;
    auto node = doc.createNode();
    node->setPos(tikz::Pos(1, 1));

    doc.beginTransaction("Change Node");
    node->setPos(tikz::Pos(2, 2));
    doc.addUndoItem(new tikz::core::UndoSetProperty(node->uid(), "text", "a"));

    // reverting the changes must not create new undo items
    int changedCount = 0;
    connect(node, &tikz::core::ConfigObject::changed, &doc, [&]() {
        ++changedCount;
        QVERIFY(doc.undoActive());
    });
    doc.cancelTransaction();
    QCOMPARE(changedCount, 2);
    QVERIFY(!doc.undoActive());
    doc.finishTransaction();

    QCOMPARE(node->pos(), tikz::Pos(1, 1));
    QCOMPARE(node->text(), QString());
    QCOMPARE(doc.historyModel()->rowCount(), 2);
}

// kate: indent-width 4; replace-tabs on;
