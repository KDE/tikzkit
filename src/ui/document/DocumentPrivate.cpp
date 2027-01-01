/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013-2016 Dominik Haumann <dhaumann@kde.org>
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

#include "DocumentPrivate.h"


#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/Document.h>

//BEGIN DEBUG
#include <tikz/core/Style.h>
//END DEBUG

#include "EditorPrivate.h"
#include "ViewPrivate.h"
#include "Renderer.h"

#include "NodeItem.h"
#include "PathItem.h"
#include "PathSelection.h"
#include "TikzScene.h"

#include <QDebug>

namespace tikz {
namespace ui {

//BEGIN DEBUG
static void connectNodes(tikz::core::Path * path, tikz::core::Node * start, tikz::core::Node * end,
                         const QString & startAnchor = QString())
{
    tikz::core::PathData data(path->document());
    data.start.setNode(start);
    data.start.setAnchor(startAnchor);
    tikz::core::MetaPos endPos(path->document());
    endPos.setNode(end);
    data.segments.push_back(tikz::core::LineSegment{endPos});
    path->setData(data);
}
//END DEBUG

DocumentPrivate::DocumentPrivate(QObject * parent)
    : tikz::ui::Document(this, parent)
{
    // register document
    tikz::ui::EditorPrivate::self()->registerDocument(this);

    // create scene
    m_pathSelection = new PathSelection(this);
    m_scene = new TikzScene(this);

    // edit the segments of a path, if it is the only selected item
    connect(m_scene, &TikzScene::selectionChanged, this, [this]() {
        const auto items = m_scene->selectedItems();
        const auto path = items.size() == 1 ? qobject_cast<PathItem *>(items.first()) : nullptr;
        m_pathSelection->setPath(path ? path->uid() : tikz::core::Uid());
    });

    connect(m_scene, SIGNAL(editModeChanged(TikzEditMode)), this, SIGNAL(editModeChanged(TikzEditMode)));
    connect(this, SIGNAL(aboutToClear()), this, SLOT(clearDocumentPrivate()));
}

DocumentPrivate::~DocumentPrivate()
{
    // purge all Nodes and Paths
    clearDocumentPrivate();

    // make sure they are gone
    Q_ASSERT(m_nodeMap.isEmpty());
    Q_ASSERT(m_nodes.isEmpty());
    Q_ASSERT(m_pathMap.isEmpty());
    Q_ASSERT(m_paths.isEmpty());

    // finally unregister document
    tikz::ui::EditorPrivate::self()->unregisterDocument(this);
}

void DocumentPrivate::clearDocumentPrivate()
{
    // free UI part of nodes and paths
    qDeleteAll(m_paths);
    m_pathMap.clear();
    m_paths.clear();

    qDeleteAll(m_nodes);
    m_nodeMap.clear();
    m_nodes.clear();
}

void DocumentPrivate::setEditMode(TikzEditMode mode)
{
    m_scene->setEditMode(mode);
}

TikzEditMode DocumentPrivate::editMode() const
{
    return m_scene->editMode();
}

tikz::Pos DocumentPrivate::scenePos(const tikz::core::MetaPos & pos) const
{
    const auto node = pos.node();
    if (node) {
        const NodeItem * nodeItem = nodeItemFromId(node->uid());
        Q_ASSERT(nodeItem != nullptr);
        return nodeItem->anchor(pos.anchor());
    }

    return Document::scenePos(pos);
}

TikzScene * DocumentPrivate::scene() const
{
    return m_scene;
}

View * DocumentPrivate::createView(QWidget * parent,
                                   tikz::ui::MainWindow * mainWindow)
{
    // construct new view, we use a dummyMainWindow interface if no mainWindow is there
    auto view = new ViewPrivate(this, parent, mainWindow ? mainWindow : tikz::ui::EditorPrivate::self()->dummyMainWindow());
    Q_ASSERT(m_views.contains(view));

//BEGIN DEBUG
    beginTransaction("Create Nodes");
    tikz::ui::NodeItem* item1 = createNodeItem();
    item1->node()->setPos(tikz::Pos(-3, 3, tikz::Unit::Centimeter));
    qDebug() << " ____" << item1->style()->uid();
    qDebug() << " ____" << item1->style()->property("style");
    item1->style()->setLineWidth(tikz::Value::veryThin());
    item1->style()->setShape(tikz::Shape::ShapeRectangle);
    item1->style()->setInnerSep(2.0_mm);
    item1->node()->setText("$\\int f(x) dx$");

    tikz::ui::NodeItem* item2 = createNodeItem();
    item2->node()->setPos(tikz::Pos(3, 3, tikz::Unit::Centimeter));
    item2->style()->setLineWidth(tikz::Value::thin());
    item2->style()->setShape(tikz::Shape::ShapeRectangle);
    item2->style()->setInnerSep(2.0_mm);
    item2->node()->setText("$\\Leftrightarrow$");
    finishTransaction();

    beginTransaction("Create Paths");

    // add a line path
    auto path = createPathItem();
    auto edge = path->path();
    edge->style()->setLineWidth(tikz::Value::semiThick());
    //edge->style()->setDoubleLine(true);
    edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
    edge->style()->setArrowHead(tikz::Arrow::ToArrow);
    connectNodes(edge, item1->node(), item2->node());
    finishTransaction();

#if 0
    item1 = m_doc->createNodeItem();
    item1->setPos(tikz::Pos(-3, 1, tikz::Unit::Centimeter));
    item1->node()->style()->setLineWidth(tikz::Value::thin());
    item1->node()->style()->setShape(tikz::Shape::ShapeRectangle);
    item1->node()->style()->setInnerSep(2.0_mm);
    item1->node()->setText("$a$");

    item2 = m_doc->createNodeItem();
    item2->node()->setPos(tikz::Pos(3, 1, tikz::Unit::Centimeter));
    item2->node()->style()->setLineWidth(tikz::Value::semiThick());
    item2->node()->style()->setShape(tikz::Shape::ShapeCircle);
    item2->node()->style()->setInnerSep(2.0_mm);
    item2->node()->setText("a");

    // an path
    path = m_doc->createPathItem();
//     path->setStartNode(item1);
//     path->setEndNode(item2);
    path->path()->style()->setLineWidth(tikz::Value::semiThick());


    item1 = m_doc->createNodeItem();
    item1->setPos(tikz::Pos(-3, -1, tikz::Unit::Centimeter));
    item1->node()->style()->setLineWidth(tikz::Value::veryThick());
    item1->node()->style()->setShape(tikz::Shape::ShapeRectangle);
    item1->node()->style()->setInnerSep(2.0_mm);
    item1->node()->setText("$\\iiint \\max$");

    item2 = m_doc->createNodeItem();
    item2->node()->setPos(tikz::Pos(3, -1, tikz::Unit::Centimeter));
    item2->node()->style()->setLineWidth(tikz::Value::ultraThick());
    item2->node()->style()->setShape(tikz::Shape::ShapeRectangle);
    item2->node()->style()->setInnerSep(2.0_mm);
    item2->node()->setText("A long text\\\\which is wrapped");

//     item2->style()->setParentStyle(item1->style());

    // an path
    path = m_doc->createPathItem();
//     path->setStartNode(item1);
//     path->setEndNode(item2);
    path->path()->style()->setLineWidth(tikz::Value::ultraThick());
    path->path()->style()->setArrowTail(tikz::Arrow::LatexArrow);
    path->path()->style()->setArrowHead(tikz::Arrow::PipeArrow);


    item1 = m_doc->createNodeItem();
    item1->setPos(tikz::Pos(-3, -3, tikz::Unit::Centimeter));
    item1->node()->style()->setLineWidth(tikz::Value::veryThick());
    item1->node()->style()->setShape(tikz::Shape::ShapeRectangle);
    item1->node()->style()->setInnerSep(2.0_mm);
    item1->node()->setText("c");

    a = item1;

    item2 = m_doc->createNodeItem();
    item2->node()->setPos(tikz::Pos(3, -3, tikz::Unit::Centimeter));
    item2->node()->style()->setDoubleLine(true);
    item2->node()->style()->setLineWidth(tikz::Value::semiThick());
    item2->node()->style()->setShape(tikz::Shape::ShapeEllipse);
    item2->node()->style()->setInnerSep(2.0_mm);
    item2->node()->style()->setMinimumWidth(2);
    item2->node()->setText("8");

    // an path
    path = m_doc->createPathItem();
//     path->setStartNode(item1);
//     path->setEndNode(item2);
    path->path()->style()->setLineWidth(tikz::Value::ultraThick());
    path->path()->style()->setBendAngle(30);
//     path->path()->style()->setCurveMode(tikz::HVLineTo);
    path->path()->style()->setArrowTail(tikz::Arrow::StealthArrow);
    path->path()->style()->setArrowHead(tikz::Arrow::ToArrow);


    // arrow demo
    for (int i = 0; i < tikz::Arrow::ArrowCount; ++i) {
        path = m_doc->createPathItem();
//         path->path()->setStartPos(QPointF(-6, i - 4));
//         path->path()->setEndPos(QPointF(-4, i - 4));
        path->path()->style()->beginConfig();
        path->path()->style()->setLineWidth(tikz::Value::ultraThick());
        path->path()->style()->setArrowTail(tikz::Arrow(i));
        path->path()->style()->setArrowHead(tikz::Arrow(i));
        path->path()->style()->endConfig();
    }

    // arrow demo
    for (int i = 0; i < tikz::Arrow::ArrowCount; ++i) {
        path = m_doc->createPathItem();
//         path->path()->setStartPos(QPointF(4, i - 4));
//         path->path()->setEndPos(QPointF(6, i - 4));
        path->path()->style()->beginConfig();
        path->path()->style()->setDoubleLine(true);
        path->path()->style()->setInnerLineWidth(tikz::Value::veryThick());
        path->path()->style()->setLineWidth(tikz::UltraThick);
        path->path()->style()->setArrowTail(tikz::Arrow(i));
        path->path()->style()->setArrowHead(tikz::Arrow(i));
        path->path()->style()->endConfig();
    }
#endif

    // test example
    {
        beginTransaction("Create Diagram");

        tikz::ui::NodeItem *n1 = createNodeItem();
        n1->node()->setPos(tikz::Pos(0, 6, tikz::Unit::Centimeter));
        n1->style()->setShape(tikz::Shape::ShapeRectangle);
        n1->style()->setInnerSep(2.0_mm);
        n1->style()->setMinimumWidth(2.0_cm);
        n1->style()->setMinimumHeight(1.5_cm);
        n1->style()->setPenColor(QColor(0, 0, 204));
        n1->style()->setFillColor(QColor(204, 204, 255));
        n1->node()->setText("Kate Part\\\\(Backend library)");

        tikz::ui::NodeItem *n2 = createNodeItem();
        n2->node()->setPos(tikz::Pos(0, 8, tikz::Unit::Centimeter));
        n2->style()->setShape(tikz::Shape::ShapeRectangle);
        n2->style()->setInnerSep(2.0_mm);
        n2->style()->setMinimumWidth(2.0_cm);
        n2->style()->setMinimumHeight(1.5_cm);
        n2->style()->setPenColor(QColor(255, 153, 51));
        n2->style()->setFillColor(QColor(255, 230, 204));
        n2->node()->setText("KTextEditor\\\\(Interfaces)");

        tikz::ui::NodeItem *n3 = createNodeItem();
        n3->node()->setPos(tikz::Pos(-5.8, 10, tikz::Unit::Centimeter));
        n3->style()->setShape(tikz::Shape::ShapeRectangle);
        n3->style()->setInnerSep(2.0_mm);
        n3->style()->setMinimumWidth(2.5_cm);
        n3->style()->setMinimumHeight(1.5_cm);
        n3->style()->setPenColor(QColor(255, 51, 51));
        n3->style()->setFillColor(QColor(255, 204, 204));
        n3->node()->setText("Kate\\\\(Application)");

        tikz::ui::NodeItem *n4 = createNodeItem();
        n4->node()->setPos(tikz::Pos(-2.9, 10, tikz::Unit::Centimeter));
        n4->style()->setShape(tikz::Shape::ShapeRectangle);
        n4->style()->setInnerSep(2.0_mm);
        n4->style()->setMinimumWidth(2.5_cm);
        n4->style()->setMinimumHeight(1.5_cm);
        n4->style()->setPenColor(QColor(255, 51, 51));
        n4->style()->setFillColor(QColor(255, 204, 204));
        n4->node()->setText("KWrite\\\\(Application)");

        tikz::ui::NodeItem *n5 = createNodeItem();
        n5->node()->setPos(tikz::Pos(0, 10, tikz::Unit::Centimeter));
        n5->style()->setShape(tikz::Shape::ShapeRectangle);
        n5->style()->setInnerSep(2.0_mm);
        n5->style()->setMinimumWidth(2.5_cm);
        n5->style()->setMinimumHeight(1.5_cm);
        n5->style()->setPenColor(QColor(255, 51, 51));
        n5->style()->setFillColor(QColor(255, 204, 204));
        n5->node()->setText("KDevelop\\\\(Application)");

        tikz::ui::NodeItem *n6 = createNodeItem();
        n6->node()->setPos(tikz::Pos(2.9, 10, tikz::Unit::Centimeter));
        n6->style()->setShape(tikz::Shape::ShapeRectangle);
        n6->style()->setInnerSep(2.0_mm);
        n6->style()->setMinimumWidth(2.5_cm);
        n6->style()->setMinimumHeight(1.5_cm);
        n6->style()->setPenColor(QColor(255, 51, 51));
        n6->style()->setFillColor(QColor(255, 204, 204));
        n6->node()->setText("Kile\\\\(Application)");

        tikz::ui::NodeItem *n7 = createNodeItem();
        n7->node()->setPos(tikz::Pos(5.8, 10, tikz::Unit::Centimeter));
        n7->style()->setShape(tikz::Shape::ShapeRectangle);
        n7->style()->setInnerSep(2.0_mm);
        n7->style()->setMinimumWidth(2.5_cm);
        n7->style()->setMinimumHeight(1.5_cm);
        n7->style()->setPenColor(QColor(255, 51, 51));
        n7->style()->setFillColor(QColor(255, 204, 204));
        n7->node()->setText("3rd party\\\\(Application)");

        //
        // paths
        //
        tikz::ui::PathItem* path = createPathItem();
        auto edge = path->path();
        connectNodes(edge, n1->node(), n2->node());
        edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
        edge->style()->setArrowHead(tikz::Arrow::LatexArrow);
        edge->style()->setPenColor(QColor(128, 128, 128));

        path = createPathItem();
        edge = path->path();
        connectNodes(edge, n2->node(), n3->node(), "west");
        edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
        edge->style()->setArrowHead(tikz::Arrow::LatexArrow);
        edge->style()->setPenColor(QColor(128, 128, 128));

        path = createPathItem();
        edge = path->path();
        connectNodes(edge, n2->node(), n4->node());
        edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
        edge->style()->setArrowHead(tikz::Arrow::LatexArrow);
        edge->style()->setPenColor(QColor(128, 128, 128));

        path = createPathItem();
        edge = path->path();
        connectNodes(edge, n2->node(), n5->node());
        edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
        edge->style()->setArrowHead(tikz::Arrow::LatexArrow);
        edge->style()->setPenColor(QColor(128, 128, 128));

        path = createPathItem();
        edge = path->path();
        connectNodes(edge, n2->node(), n6->node());
        edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
        edge->style()->setArrowHead(tikz::Arrow::LatexArrow);
        edge->style()->setPenColor(QColor(128, 128, 128));

        path = createPathItem();
        edge = path->path();
        connectNodes(edge, n2->node(), n7->node(), "east");
        edge->style()->setArrowTail(tikz::Arrow::LatexArrow);
        edge->style()->setArrowHead(tikz::Arrow::LatexArrow);
        edge->style()->setPenColor(QColor(128, 128, 128));

        finishTransaction();
    }
//END DEBUG

    // return view
    return view;
}

QVector<View *> DocumentPrivate::views() const
{
    return m_views;
}

void DocumentPrivate::registerView(tikz::ui::View * view)
{
    Q_ASSERT(! m_views.contains(view));
    m_views.append(view);
}

void DocumentPrivate::unregisterView(tikz::ui::View * view)
{
    Q_ASSERT(m_views.contains(view));
    m_views.remove(m_views.indexOf(view));
}

QVector<NodeItem*> DocumentPrivate::nodeItems() const
{
    return m_nodes;
}

QVector<PathItem*> DocumentPrivate::pathItems() const
{
    return m_paths;
}

NodeItem * DocumentPrivate::createNodeItem()
{
    // create node
    tikz::core::Node * node = qobject_cast<tikz::core::Node*>(Document::createNode());
    Q_ASSERT(m_nodeMap.contains(node->uid()));

    return m_nodeMap[node->uid()];
}

tikz::ui::PathItem * DocumentPrivate::createPathItem()
{
    // create path
    auto path = Document::createPath(); // FIXME: type
    Q_ASSERT(m_pathMap.contains(path->uid()));

    return m_pathMap[path->uid()];
}

void DocumentPrivate::deleteNodeItem(NodeItem * node)
{
    // delete node from id
    const auto uid = node->uid();
    Q_ASSERT(m_nodeMap.contains(uid));
    Document::deleteEntity(node->node());
    Q_ASSERT(! m_nodeMap.contains(uid));
}

void DocumentPrivate::deletePathItem(tikz::ui::PathItem * path)
{
    // delete path from id
    const auto uid = path->uid();
    Q_ASSERT(m_pathMap.contains(uid));
    Document::deleteEntity(path->path());
    Q_ASSERT(! m_pathMap.contains(uid));
}

tikz::core::Entity * DocumentPrivate::applyCreateEntity(const tikz::core::Uid & uid, EntityType type, int index)
{
    // create entity by tikz::core::Document
    auto entity = Document::applyCreateEntity(uid, type, index);

    // the items have the same order as the entities
    int nodeIndex = m_nodes.size();
    int pathIndex = m_paths.size();
    TikzItem * above = nullptr;
    if (index >= 0) {
        const auto uids = entities();
        for (int i = uids.size() - 1; i > index; --i) {
            if (NodeItem * nodeItem = m_nodeMap.value(uids[i])) {
                --nodeIndex;
                above = nodeItem;
            } else if (PathItem * pathItem = m_pathMap.value(uids[i])) {
                --pathIndex;
                above = pathItem;
            }
        }
    }

    switch (type) {
        case tikz::EntityType::Node: {
            auto node = qobject_cast<tikz::core::Node *>(entity);
            Q_ASSERT(uid == node->uid());
            Q_ASSERT(! m_nodeMap.contains(uid));

            // create GUI item
            NodeItem * nodeItem = new NodeItem(node);
            m_nodes.insert(nodeIndex, nodeItem);
            m_nodeMap.insert(uid, nodeItem);

            // add to scene
            m_scene->addItem(nodeItem, above);

            break;
        }
        case tikz::EntityType::Path: {
            auto path = qobject_cast<tikz::core::Path *>(entity);
            Q_ASSERT(uid == path->uid());
            Q_ASSERT(! m_pathMap.contains(uid));

            // create GUI item
            auto * pathItem = new tikz::ui::PathItem(path);
            m_paths.insert(pathIndex, pathItem);
            m_pathMap.insert(uid, pathItem);

            // add to scene
            m_scene->addItem(pathItem, above);

            break;
        }
        case tikz::EntityType::Style:
            // nothing to do
            break;
        default: Q_ASSERT(false);
    }

    return entity;
}

void DocumentPrivate::applyDeleteEntity(const tikz::core::Uid & uid)
{
    switch (uid.entityType()) {
        case tikz::EntityType::Node: {
            Q_ASSERT(m_nodeMap.contains(uid));

            // get NodeItem
            NodeItem * nodeItem = m_nodeMap[uid];

            // remove from scene
            m_scene->removeItem(nodeItem);

            const int index = m_nodes.indexOf(nodeItem);
            Q_ASSERT(index >= 0);

            // delete item
            m_nodeMap.remove(uid);
            m_nodes.remove(index);
            delete nodeItem;
            break;
        }
        case tikz::EntityType::Path: {
            Q_ASSERT(m_pathMap.contains(uid));

            // get NodeItem
            PathItem * pathItem = m_pathMap[uid];

            // remove from scene
            m_scene->removeItem(pathItem);

            const int index = m_paths.indexOf(pathItem);
            Q_ASSERT(index >= 0);

            // delete item
            m_pathMap.remove(uid);
            m_paths.remove(index);
            delete pathItem;
            break;
        }
        case tikz::EntityType::Style:
            // nothing to do
            break;
        default: Q_ASSERT(false);
    }

    tikz::core::Document::applyDeleteEntity(uid);
}

NodeItem * DocumentPrivate::nodeItemFromId(const tikz::core::Uid & uid) const
{
    if (! uid.isValid()) {
        return nullptr;
    }

    Q_ASSERT(m_nodeMap.contains(uid));
    return m_nodeMap[uid];
}

PathSelection * DocumentPrivate::pathSelection() const
{
    return m_pathSelection;
}

PathGeometry::BorderFunction DocumentPrivate::nodeBorderFunction() const
{
    return [this](const tikz::core::Node * node, qreal rad) {
        // While moving a node, the position of its NodeItem is updated a bit later.
        // Therefore, only use the NodeItem for the shape, but not for the position.
        const NodeItem * nodeItem = nodeItemFromId(node->uid());
        return nodeItem->contactPoint(QString(), rad) - nodeItem->pos() + QPointF(node->pos());
    };
}

tikz::ui::PathItem * DocumentPrivate::pathItemFromId(const tikz::core::Uid & uid) const
{
    if (! uid.isValid()) {
        return nullptr;
    }

    Q_ASSERT(m_pathMap.contains(uid));
    return m_pathMap[uid];
}

}
}

// kate: indent-width 4; replace-tabs on;
