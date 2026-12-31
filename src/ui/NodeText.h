/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013-2014 Dominik Haumann <dhaumann@kde.org>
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

#ifndef TIKZ_UI_NODE_TEXT_ITEM_H
#define TIKZ_UI_NODE_TEXT_ITEM_H

#include "DrawShape.h"
#include "TexGenerator.h"

#include <tikz/core/tikz.h>

#include <QObject>
#include <QRectF>
#include <QString>

namespace tikz {
namespace ui {

class NodeItem;

/**
 * The text of a node.
 *
 * The text is created by LaTeX in the background. As soon as it is available, the
 * signal changed() of the tikz::core::Node is emitted.
 */
class NodeText : public QObject
{
    Q_OBJECT

    public:
        /**
         * Constructor
         */
        explicit NodeText(NodeItem * node);

        /**
         * Returns the size of the text, centered at (0, 0).
         */
        QRectF textRect() const;

        /**
         * Returns the shapes to draw the text, centered at (0, 0).
         */
        DrawShapes shapes() const;

    private Q_SLOTS:
        void updateImage();
        void readSvgFile(const QString & file);

    private:
        NodeItem * m_node;
        tex::TexGenerator m_texGenerator;

        // the text and alignment of the current image
        QString m_text;
        tikz::TextAlignment m_textAlign = tikz::TextAlignment::AlignCenter;

        QRectF m_textRect;
        DrawShapes m_shapes;
};

}
}

#endif // TIKZ_UI_NODE_TEXT_ITEM_H

// kate: indent-width 4; replace-tabs on;
