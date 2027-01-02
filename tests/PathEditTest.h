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

#ifndef TIKZKIT_PATH_EDIT_TEST_H
#define TIKZKIT_PATH_EDIT_TEST_H

#include <QObject>

/**
 * Edits paths like a user with the mouse, the keyboard, the context menu, and the
 * property browser. Each change has to be exactly one undo step.
 */
class PathEditTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void testMovePoint();
    void testMovePointToAnchor();
    void testCancelMovePoint();
    void testCancelCurve();
    void testInsertAndDeletePoint();
    void testDeletePath();
    void testDeleteSeveralItems();
    void testActiveSegment();
    void testContextMenu();
    void testBend();
    void testBendClosingLine();
    void testControlPoints();
    void testInOutControlPoints();

    void testDrawPath();
    void testDrawClosedPath();
    void testDrawKeys();
    void testDrawAttachesNodes();
    void testUndoWhileDrawing();
    void testCloseWhileDrawing();

    void testPropertyBrowser();
    void testPointInPropertyBrowser();
    void testUndoOfSelectedPath();
};

#endif // TIKZKIT_PATH_EDIT_TEST_H

// kate: indent-width 4; replace-tabs on;
