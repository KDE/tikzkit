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

#ifndef TIKZKIT_PATH_TEST_H
#define TIKZKIT_PATH_TEST_H

#include <QObject>

/**
 * Tests the model of a path: segments, undo and redo, nodes, and saving.
 */
class PathTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void testSegments();
    void testUndo();
    void testMerge();
    void testChangedSignal();
    void testNodeChanges();
    void testDeleteNode();
    void testSaveAndLoad();
    void testLoadOldFile();
    void testTikzCode();
};

#endif // TIKZKIT_PATH_TEST_H

// kate: indent-width 4; replace-tabs on;
