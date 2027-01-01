/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2026 Dominik Haumann <dhaumann@kde.org>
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

#ifndef TIKZKIT_VIEW_TEST_H
#define TIKZKIT_VIEW_TEST_H

#include <QObject>

/**
 * Tests the view with zooming and scrolling, and edits nodes like a user with the
 * mouse and the keyboard.
 */
class ViewTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    // view
    void testRealSize();
    void testImage();
    void testZoom();
    void testScroll();
    void testResize();

    // nodes
    void testSelect();
    void testMoveNode();
    void testMoveSeveralNodes();
    void testCancelMoveNode();
    void testDeleteWhileMoving();
    void testUndoDeleteKeepsOrder();
    void testMoveHandle();
    void testResizeNode();
    void testRotateNode();
    void testSetText();
};

#endif // TIKZKIT_VIEW_TEST_H

// kate: indent-width 4; replace-tabs on;
