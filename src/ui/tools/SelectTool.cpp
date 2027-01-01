/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2014 Dominik Haumann <dhaumann@kde.org>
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

#include "SelectTool.h"

#include "NodeItem.h"
#include "PathItem.h"
#include <tikz/core/Path.h>
#include <tikz/core/Transaction.h>
#include <tikz/core/Style.h>
#include "Document.h"

#include <QKeyEvent>


namespace tikz {
namespace ui {

SelectTool::SelectTool(tikz::ui::Document * doc, TikzScene * scene)
    : AbstractTool(doc, scene)
{
}

SelectTool::~SelectTool()
{
}

void SelectTool::keyPressEvent(QKeyEvent * event)
{
    // all other keys are handled by the scene, e.g. to delete the selected items
    static const QVector<int> keys = {Qt::Key_N, Qt::Key_M, Qt::Key_E, Qt::Key_C, Qt::Key_V};
    if (! keys.contains(event->key())) {
        event->ignore();
        return;
    }

    if (event->key() == Qt::Key_N) {
        tikz::core::Transaction transaction(document(), QStringLiteral("Create Node"));
        tikz::ui::NodeItem * node = document()->createNodeItem();
        node->setPos(tikz::Pos(0, 0));
        node->style()->setShape(tikz::Shape::ShapeRectangle);
        node->style()->setMinimumWidth(4.0_mm);
        node->style()->setMinimumHeight(4.0_mm);
    }

    if (event->key() == Qt::Key_M) {
        tikz::core::Transaction transaction(document(), QStringLiteral("Create Node"));
        tikz::ui::NodeItem * node = document()->createNodeItem();
        node->setPos(tikz::Pos(0, 0));
        node->style()->setMinimumWidth(4.0_mm);
        node->style()->setMinimumHeight(4.0_mm);
        node->node()->setText("x");
    }

    if (event->key() == Qt::Key_E) {
        tikz::core::Transaction transaction(document(), QStringLiteral("Create Edge"));
        auto path = document()->createPathItem();
        tikz::core::PathData data(document());
        const tikz::Pos end(1, 0, tikz::Unit::Centimeter);
        data.segments.push_back(tikz::core::LineSegment{tikz::core::MetaPos(end.toString(), document())});
        path->path()->setData(data);
        path->path()->style()->setArrowHead(tikz::Arrow::ToArrow);
    }

    if (event->key() == Qt::Key_C) {
        tikz::core::Transaction transaction(document(), QStringLiteral("Create Ellipse"));
        tikz::ui::NodeItem * node = document()->createNodeItem();
        node->setPos(tikz::Pos(0, 0));
        node->style()->setShape(tikz::Shape::ShapeEllipse);
        node->style()->setMinimumWidth(4.0_mm);
        node->style()->setMinimumHeight(4.0_mm);
    }

    if (event->key() == Qt::Key_V) {
        tikz::core::Transaction transaction(document(), QStringLiteral("Create Ellipse"));
        tikz::ui::NodeItem * node = document()->createNodeItem();
        node->setPos(tikz::Pos(0, 0));
        node->style()->setShape(tikz::Shape::ShapeEllipse);
        node->style()->setMinimumWidth(1.0_mm);
        node->style()->setMinimumHeight(1.0_mm);
        node->style()->setInnerSep(0.0_mm);
    }
}

}
}

// kate: indent-width 4; replace-tabs on;
