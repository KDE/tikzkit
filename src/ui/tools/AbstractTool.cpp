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

#include "AbstractTool.h"
#include "TikzScene.h"

#include <QKeyEvent>

namespace tikz {
namespace ui {

AbstractTool::AbstractTool(tikz::ui::Document * doc, TikzScene * scene)
    : QObject(scene)
    , m_document(doc)
    , m_scene(scene)
{
    Q_ASSERT(doc);
    Q_ASSERT(scene);
}

AbstractTool::~AbstractTool()
{
}

TikzScene * AbstractTool::scene() const
{
    return m_scene;
}

tikz::ui::Document * AbstractTool::document() const
{
    return m_document;
}

bool AbstractTool::grabsEvents() const
{
    return false;
}

void AbstractTool::mouseMoveEvent(MouseEvent * event)
{
    Q_UNUSED(event)
}

void AbstractTool::mousePressEvent(MouseEvent * event)
{
    Q_UNUSED(event)
}

void AbstractTool::mouseReleaseEvent(MouseEvent * event)
{
    Q_UNUSED(event)
}

void AbstractTool::mouseDoubleClickEvent(MouseEvent * event)
{
    Q_UNUSED(event)
}

void AbstractTool::keyPressEvent(QKeyEvent * event)
{
    event->ignore();
}

}
}

// kate: indent-width 4; replace-tabs on;
