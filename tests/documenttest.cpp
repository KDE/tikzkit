#include "documenttest.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QMetaProperty>
#include <QTemporaryDir>
#include <QUndoStack>
#include <QUrl>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/MetaPos.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/Transaction.h>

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
    style->setTextOpacity(0.7);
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
    auto parent = doc.createStyle();
    QCOMPARE(doc.historyModel()->rowCount(), 2);

    QSignalSpy spy(&doc, &tikz::core::Document::changed);

    // setting the same value again changes nothing
    node->setText("a");
    node->setText("a");
    QCOMPARE(doc.historyModel()->rowCount(), 3);
    QCOMPARE(spy.count(), 1);

    node->style()->setParentStyle(parent->uid());
    node->style()->setParentStyle(parent->uid());
    QCOMPARE(doc.historyModel()->rowCount(), 4);
    QCOMPARE(spy.count(), 2);

    doc.undo();
    QCOMPARE(node->style()->parentStyle(), doc.style()->uid());
    doc.undo();
    QCOMPARE(node->text(), QString());

    doc.redo();
    QCOMPARE(node->text(), QString("a"));
    doc.redo();
    QCOMPARE(node->style()->parentStyle(), parent->uid());
    QCOMPARE(doc.historyModel()->rowCount(), 4);
}

void DocumentTest::testOwnStyle()
{
    // each node and path has its own style, which cannot be replaced from outside
    tikz::core::Document doc;
    const auto node = doc.createNode()->uid();
    const auto path = doc.createPath()->uid();
    QCOMPARE(doc.historyModel()->rowCount(), 2);
    const auto nodeStyle = node.entity<tikz::core::Node>()->styleUid();
    const auto pathStyle = path.entity<tikz::core::Path>()->styleUid();
    QVERIFY(nodeStyle.isValid());
    QVERIFY(pathStyle.isValid());
    QVERIFY(nodeStyle != pathStyle);
    QVERIFY(!node.entity()->setProperty("style", QVariant::fromValue(pathStyle)));
    QVERIFY(!path.entity()->setProperty("style", QVariant::fromValue(nodeStyle)));

    // same style after undo and redo
    doc.undo();
    doc.undo();
    QVERIFY(doc.entities().isEmpty());
    doc.redo();
    doc.redo();
    QCOMPARE(node.entity<tikz::core::Node>()->styleUid(), nodeStyle);
    QCOMPARE(path.entity<tikz::core::Path>()->styleUid(), pathStyle);
}

void DocumentTest::testStyleProperties_data()
{
    using namespace tikz;

    // for each property a value that differs from the default value
    QTest::addColumn<QVariant>("value");
    QTest::newRow("penStyle") << QVariant::fromValue(PenStyle::DottedLine);
    QTest::newRow("lineWidth") << QVariant::fromValue(Value(3));
    QTest::newRow("doubleLine") << QVariant(true);
    QTest::newRow("innerLineWidth") << QVariant::fromValue(Value(4));
    QTest::newRow("penOpacity") << QVariant(0.1);
    QTest::newRow("fillOpacity") << QVariant(0.2);
    QTest::newRow("penColor") << QVariant(QColor(Qt::red));
    QTest::newRow("innerLineColor") << QVariant(QColor(Qt::green));
    QTest::newRow("fillColor") << QVariant(QColor(Qt::blue));
    QTest::newRow("rotation") << QVariant(45.0);
    QTest::newRow("radiusX") << QVariant::fromValue(Value(5));
    QTest::newRow("radiusY") << QVariant::fromValue(Value(6));
    QTest::newRow("arrowTail") << QVariant::fromValue(Arrow::ToArrow);
    QTest::newRow("arrowHead") << QVariant::fromValue(Arrow::LatexArrow);
    QTest::newRow("shortenStart") << QVariant::fromValue(Value(7));
    QTest::newRow("shortenEnd") << QVariant::fromValue(Value(8));
    QTest::newRow("textAlign") << QVariant::fromValue(TextAlignment::AlignRight);
    QTest::newRow("textOpacity") << QVariant(0.3);
    QTest::newRow("shape") << QVariant::fromValue(Shape::ShapeCircle);
    QTest::newRow("innerSep") << QVariant::fromValue(Value(9));
    QTest::newRow("outerSep") << QVariant::fromValue(Value(10));
    QTest::newRow("minimumHeight") << QVariant::fromValue(Value(11));
    QTest::newRow("minimumWidth") << QVariant::fromValue(Value(12));
}

void DocumentTest::testStyleProperties()
{
    QFETCH(QVariant, value);
    const QByteArray name = QTest::currentDataTag();

    tikz::core::Document doc;
    auto style = doc.createNode()->style();
    const int steps = doc.historyModel()->rowCount();
    const QMetaProperty property = style->metaObject()->property(style->metaObject()->indexOfProperty(name.constData()));
    QVERIFY(property.isValid());
    const QVariant defaultValue = property.read(style);
    QVERIFY(defaultValue != value);

    auto isSet = [style, setName = QByteArray(name + "Set")]() {
        bool result = false;
        const bool ok = QMetaObject::invokeMethod(style, setName.constData(), Q_RETURN_ARG(bool, result));
        return ok && result;
    };
    QVERIFY(!isSet());

    // each change is one undo step, and emits changed() once
    QSignalSpy spy(&doc, &tikz::core::Document::changed);
    QVERIFY(property.write(style, value));
    QVERIFY(property.write(style, value));
    QCOMPARE(property.read(style), value);
    QVERIFY(isSet());
    QCOMPARE(doc.historyModel()->rowCount(), steps + 1);
    QCOMPARE(spy.count(), 1);

    // save and load
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("style.tikzkit"));
    QVERIFY(doc.saveAs(url));
    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(property.read(loaded.nodes().first().entity<tikz::core::Node>()->style()), value);
    QCOMPARE(loaded.historyModel()->rowCount(), 0);

    // undo restores that the property is not set
    doc.undo();
    QCOMPARE(property.read(style), defaultValue);
    QVERIFY(!isSet());
    doc.redo();
    QCOMPARE(property.read(style), value);
    QVERIFY(isSet());

    // unset
    QVERIFY(property.reset(style));
    QCOMPARE(property.read(style), defaultValue);
    QVERIFY(!isSet());
    QCOMPARE(doc.historyModel()->rowCount(), steps + 2);
    doc.undo();
    QCOMPARE(property.read(style), value);
    doc.redo();

    // same with the value of the document, except for the outer separation
    QVERIFY(property.write(doc.style(), value));
    if (name == "innerLineWidth") {
        QCOMPARE(property.read(style), defaultValue);
        doc.style()->setDoubleLine(true);
    }
    QCOMPARE(property.read(style), name == "outerSep" ? defaultValue : value);
    QVERIFY(!isSet());
}

void DocumentTest::testStyleWithoutDocument()
{
    tikz::core::Style style;
    QSignalSpy spy(&style, &tikz::core::Style::changed);
    style.setLineWidth(tikz::Value(3));
    QCOMPARE(style.lineWidth(), tikz::Value(3));
    QCOMPARE(spy.count(), 1);
    style.unsetLineWidth();
    QVERIFY(!style.lineWidthSet());
    QCOMPARE(spy.count(), 2);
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
    node->setText("a");

    // reverting the changes must not create new undo items
    int changedCount = 0;
    connect(node, &tikz::core::ConfigObject::changed, &doc, [&]() {
        ++changedCount;
    });
    doc.cancelTransaction();
    QCOMPARE(changedCount, 2);
    doc.finishTransaction();

    QCOMPARE(node->pos(), tikz::Pos(1, 1));
    QCOMPARE(node->text(), QString());
    QCOMPARE(doc.historyModel()->rowCount(), 2);
}

void DocumentTest::testUndoDeleteKeepsOrder()
{
    // The order of the entities is the drawing order in the editor. In the TikZ
    // code, all nodes come first, followed by all paths.
    tikz::core::Document doc;
    const QVector<tikz::core::Uid> uids = {
        doc.createNode()->uid(), doc.createPath()->uid(), doc.createNode()->uid(),
        doc.createPath()->uid(), doc.createNode()->uid()
    };
    const auto order = doc.entities();
    const QString code = doc.tikzCode();

    for (const auto & uid : uids) {
        doc.deleteEntity(uid.entity());
        QVERIFY(!doc.entities().contains(uid));
        doc.undo();
        QCOMPARE(doc.entities(), order);
        QCOMPARE(doc.tikzCode(), code);
    }

    // several entities in one undo step, not in document order
    {
        tikz::core::Transaction transaction(&doc, "Delete");
        for (int i : {3, 0, 4, 1}) {
            doc.deleteEntity(uids[i].entity());
        }
    }
    const auto remaining = doc.entities();
    for (int i = 0; i < 2; ++i) {
        doc.undo();
        QCOMPARE(doc.entities(), order);
        QCOMPARE(doc.tikzCode(), code);
        doc.redo();
        QCOMPARE(doc.entities(), remaining);
    }
}

void DocumentTest::testDeleteRemovesStyle()
{
    tikz::core::Document doc;
    const auto node = doc.createNode()->uid();
    const auto path = doc.createPath()->uid();
    node.entity<tikz::core::Node>()->style()->setLineWidth(tikz::Value(3));
    path.entity<tikz::core::Path>()->style()->setLineWidth(tikz::Value(4));
    const auto entities = doc.entities();
    const QString code = doc.tikzCode();
    const int steps = doc.historyModel()->rowCount();

    // the style is deleted in the same undo step
    doc.deleteEntity(node.entity());
    doc.deleteEntity(path.entity());
    QVERIFY(doc.entities().isEmpty());
    QCOMPARE(doc.historyModel()->rowCount(), steps + 2);

    for (int i = 0; i < 2; ++i) {
        doc.undo();
        doc.undo();
        QCOMPARE(doc.entities(), entities);
        QCOMPARE(doc.tikzCode(), code);
        QCOMPARE(node.entity<tikz::core::Node>()->style()->lineWidth(), tikz::Value(3));
        QCOMPARE(path.entity<tikz::core::Path>()->style()->lineWidth(), tikz::Value(4));
        doc.redo();
        doc.redo();
        QVERIFY(doc.entities().isEmpty());
    }

    // the restored style still inherits from the style of the document
    doc.undo();
    auto style = path.entity<tikz::core::Path>()->style();
    QCOMPARE(style->parentStyle(), doc.style()->uid());
    QSignalSpy spy(style, &tikz::core::Style::changed);
    doc.style()->setPenColor(Qt::red);
    QCOMPARE(style->penColor(), QColor(Qt::red));
    QCOMPARE(spy.count(), 1);
}

void DocumentTest::testDeleteParentStyle()
{
    // document style -> a -> b -> c, d
    tikz::core::Document doc;
    QVector<tikz::core::Uid> uids;
    for (int i = 0; i < 4; ++i) {
        uids.append(doc.createStyle()->uid());
    }
    auto style = [&uids](int i) { return uids[i].entity<tikz::core::Style>(); };
    style(1)->setParentStyle(uids[0]);
    style(2)->setParentStyle(uids[1]);
    style(3)->setParentStyle(uids[1]);
    style(0)->setLineWidth(tikz::Value(3));
    style(1)->setLineWidth(tikz::Value(4));
    QCOMPARE(style(2)->lineWidth(), tikz::Value(4));
    const int steps = doc.historyModel()->rowCount();

    // the children inherit from the parent of the deleted style
    doc.deleteEntity(style(1));
    QCOMPARE(doc.historyModel()->rowCount(), steps + 1);
    QCOMPARE(style(2)->parentStyle(), uids[0]);
    QCOMPARE(style(3)->parentStyle(), uids[0]);
    QCOMPARE(style(2)->lineWidth(), tikz::Value(3));

    doc.undo();
    QCOMPARE(style(1)->parentStyle(), uids[0]);
    QCOMPARE(style(2)->parentStyle(), uids[1]);
    QCOMPARE(style(3)->parentStyle(), uids[1]);

    // changes are propagated through the restored style
    {
        QSignalSpy spy(style(2), &tikz::core::Style::changed);
        style(1)->unsetLineWidth();
        QCOMPARE(spy.count(), 1);
        style(0)->setLineWidth(tikz::Value(5));
        QCOMPARE(style(2)->lineWidth(), tikz::Value(5));
        QCOMPARE(spy.count(), 2);
    }

    // same after loading
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("styles.tikzkit"));
    QVERIFY(doc.saveAs(url));
    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    auto loadedStyle = [&loaded, &uids](int i) {
        return tikz::core::Uid(uids[i].id(), &loaded).entity<tikz::core::Style>();
    };
    QCOMPARE(loadedStyle(2)->parentStyle(), loadedStyle(1)->uid());
    QSignalSpy spy(loadedStyle(2), &tikz::core::Style::changed);
    loadedStyle(0)->setLineWidth(tikz::Value(6));
    QCOMPARE(loadedStyle(2)->lineWidth(), tikz::Value(6));
    QCOMPARE(spy.count(), 1);
    loaded.deleteEntity(loadedStyle(1));
    QCOMPARE(loadedStyle(2)->parentStyle(), loadedStyle(0)->uid());
}

// kate: indent-width 4; replace-tabs on;
