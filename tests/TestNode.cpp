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
#include "TestNode.h"

#include <QtTest/QTest>
#include <QUrl>
#include <QTemporaryDir>
#include <QColor>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/Style.h>

QTEST_MAIN(NodeTest)

void NodeTest::initTestCase()
{
}

void NodeTest::cleanupTestCase()
{
}

void NodeTest::testPos()
{
    tikz::core::Document doc;
    auto n = doc.createNode();

    // initially (0, 0)
    QCOMPARE(n->pos(), tikz::Pos(0, 0));

    n->setPos(tikz::Pos(1, 1));
    QCOMPARE(n->pos(), tikz::Pos(1, 1));
}

void NodeTest::testSaveColors()
{
    const QColor penColor(255, 0, 0, 128);
    const QColor fillColor(Qt::transparent);
    const QColor innerLineColor(0, 128, 255);

    tikz::core::Document doc;
    auto node = doc.createNode();
    node->style()->setPenColor(penColor);
    node->style()->setFillColor(fillColor);
    node->style()->setInnerLineColor(innerLineColor);

    // save and load
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("colors.tikzkit"));
    QVERIFY(doc.saveAs(url));
    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    auto style = loaded.nodes().first().entity<tikz::core::Node>()->style();
    QCOMPARE(style->penColor(), penColor);
    QCOMPARE(style->fillColor(), fillColor);
    QCOMPARE(style->innerLineColor(), innerLineColor);

    // undo of deleting a node
    doc.deleteEntity(node);
    doc.undo();
    style = doc.nodes().first().entity<tikz::core::Node>()->style();
    QCOMPARE(style->penColor(), penColor);
    QCOMPARE(style->fillColor(), fillColor);
    QCOMPARE(style->innerLineColor(), innerLineColor);
}

// kate: indent-width 4; replace-tabs on;
