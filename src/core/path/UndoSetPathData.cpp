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

#include "UndoSetPathData.h"
#include "Document.h"
#include "Path.h"

namespace tikz {
namespace core {

UndoSetPathData::UndoSetPathData(Document * doc)
    : UndoItem("Change Path", doc)
    , m_undoData(doc)
    , m_redoData(doc)
{
}

UndoSetPathData::UndoSetPathData(const Uid & pathUid, const PathData & newData)
    : UndoItem("Change Path", pathUid.document())
    , m_pathUid(pathUid)
    , m_undoData(pathUid.entity<Path>()->data())
    , m_redoData(newData)
{
}

UndoSetPathData::~UndoSetPathData()
{
}

void UndoSetPathData::undo()
{
    auto path = m_pathUid.entity<Path>();
    Q_ASSERT(path != nullptr);
    path->applyData(m_undoData);
}

void UndoSetPathData::redo()
{
    auto path = m_pathUid.entity<Path>();
    Q_ASSERT(path != nullptr);
    path->applyData(m_redoData);
}

bool UndoSetPathData::mergeWith(const UndoItem * command)
{
    // only merge when command is of correct type
    auto other = static_cast<const UndoSetPathData*>(command);
    if (m_pathUid != other->m_pathUid) {
        return false;
    }

    m_redoData = other->m_redoData;
    return true;
}

void UndoSetPathData::loadData(const QJsonObject & json)
{
    m_pathUid = Uid(json["uid"].toString(), document());
    m_redoData.load(json["data"].toObject());
}

QJsonObject UndoSetPathData::saveData() const
{
    QJsonObject json;
    json["type"] = "path-set-data";
    json["uid"] = m_pathUid.toString();
    json["data"] = m_redoData.save();
    return json;
}

}
}

// kate: indent-width 4; replace-tabs on;
