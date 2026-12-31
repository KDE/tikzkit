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

#include "ProxyTool.h"
#include "SelectTool.h"
#include "NodeTool.h"
#include "PathTool.h"
#include "DocumentPrivate.h"
#include "DrawPathTool.h"
#include "TikzScene.h"
#include "NodeItem.h"
#include "PathItem.h"

#include <QDebug>
#include <QKeyEvent>

namespace tikz {
namespace ui {

ProxyTool::ProxyTool(DocumentPrivate * doc, TikzScene * scene)
    : AbstractTool(doc, scene)
    , m_tool(nullptr)
    , m_doc(doc)
{
    // keep track of selected items to always select correct tool
    connect(scene, &TikzScene::selectionChanged, this, &ProxyTool::updateTool);
    connect(scene, &TikzScene::editModeChanged, this, &ProxyTool::updateTool);

    // update tool once now
    updateTool();
}

ProxyTool::~ProxyTool()
{
    delete m_tool;
}

bool ProxyTool::grabsEvents() const
{
    return m_tool->grabsEvents();
}

void ProxyTool::mouseDoubleClickEvent(MouseEvent * event)
{
    m_tool->mouseDoubleClickEvent(event);
}

void ProxyTool::mouseMoveEvent(MouseEvent * event)
{
    m_tool->mouseMoveEvent(event);
}

void ProxyTool::mousePressEvent(MouseEvent * event)
{
    m_tool->mousePressEvent(event);
}

void ProxyTool::mouseReleaseEvent(MouseEvent * event)
{
    m_tool->mouseReleaseEvent(event);
}

void ProxyTool::keyPressEvent(QKeyEvent * event)
{
    m_tool->keyPressEvent(event);
}

void ProxyTool::updateTool()
{
    qDebug() << "ProxyTool::updateTool(): Changing tool";
    if (m_tool) {
        delete m_tool;
        m_tool = nullptr;
    }

    if (scene()->editMode() == TikzEditMode::ModePlaceEdge) {
        m_tool = new DrawPathTool(m_doc, scene());
        return;
    }

    const auto items = scene()->selectedItems();
    if (items.size() == 1) {
        if (auto node = qobject_cast<NodeItem *>(items.first())) {
            m_tool = new NodeTool(node, scene());
        } else if (auto path = qobject_cast<PathItem *>(items.first())) {
            m_tool = new PathTool(path, scene());
        }
    }

    //
    // make sure we always have a valid tool
    //
    if (! m_tool) {
        m_tool = new SelectTool(document(), scene());
    }
}

}
}

// kate: indent-width 4; replace-tabs on;
