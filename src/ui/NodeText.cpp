/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013 Dominik Haumann <dhaumann@kde.org>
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

#include "NodeText.h"
#include "NodeItem.h"
#include "SvgShapes.h"

#include <tikz/core/Node.h>
#include <tikz/core/Style.h>

#include <QSvgRenderer>

namespace tikz {
namespace ui {

NodeText::NodeText(NodeItem * node)
    : QObject()
    , m_node(node)
    , m_texGenerator(this)
{
    connect(&m_texGenerator, &tex::TexGenerator::svgReady, this, &NodeText::readSvgFile);
    connect(node->node(), &tikz::core::Node::changed, this, &NodeText::updateImage);
}

QRectF NodeText::textRect() const
{
    return m_textRect;
}

DrawShapes NodeText::shapes() const
{
    DrawShapes shapes = m_shapes;
    for (DrawShape & shape : shapes) {
        shape.opacity *= m_node->style()->textOpacity();
    }
    return shapes;
}

void NodeText::updateImage()
{
    const QString newText = m_node->node()->text();
    const tikz::TextAlignment newTextAlign = m_node->style()->textAlign();

    // creating an image is slow, therefore ignore all other changes
    if (newText == m_text && (newTextAlign == m_textAlign || newText.isEmpty())) {
        return;
    }
    m_text = newText;
    m_textAlign = newTextAlign;
    m_texGenerator.generateImage(m_text, m_textAlign);
}

void NodeText::readSvgFile(const QString & file)
{
    QSvgRenderer renderer(file);
    m_textRect = renderer.isValid() ? renderer.viewBoxF() : QRectF();
    m_shapes = tex::svgShapes(&renderer);

    // center the text, and flip it: the y axis of TikZ points upwards
    const QPointF center = m_textRect.center();
    const QTransform transform = QTransform::fromTranslate(-center.x(), -center.y()) * QTransform::fromScale(1, -1);
    for (DrawShape & shape : m_shapes) {
        shape.path = transform.map(shape.path);
    }
    m_textRect.moveCenter(QPointF(0, 0));

    Q_EMIT m_node->node()->changed();
}

}
}

// kate: indent-width 4; replace-tabs on;
