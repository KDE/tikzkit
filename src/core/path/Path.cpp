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

#include "Path.h"
#include "Style.h"
#include "Visitor.h"
#include "Document.h"
#include "Node.h"
#include "UndoSetPathData.h"

#include <algorithm>
#include <vector>

namespace tikz {
namespace core {

class PathPrivate
{
    public:
        PathPrivate(Document * doc) : data(doc) {}

        // this path's style
        Uid styleUid;
        Style * style = nullptr;

        // start and all segments
        PathData data;

        // connections to the changed() signal of all nodes in data
        std::vector<QMetaObject::Connection> nodeConnections;
};

Path::Path(const Uid & uid)
    : Entity(uid)
    , d(new PathPrivate(uid.document()))
{
    applyStyle(Uid());
}

Path::~Path()
{
    if (d->style) {
        delete d->style;
        d->style = nullptr;
    }

    delete d;
}

tikz::EntityType Path::entityType() const
{
    return EntityType::Path;
}

void Path::detachFromNode(Node * node)
{
    Q_ASSERT(node != nullptr);

    PathData newData = d->data;
    for (int i = 0; i < newData.pointCount(); ++i) {
        if (newData.point(i).node() == node) {
            // keeps the current position
            MetaPos pos = newData.point(i);
            pos.setNode(nullptr);
            newData.setPoint(i, pos);
        }
    }
    setData(newData);
}

bool Path::accept(Visitor & visitor)
{
    visitor.visit(this);
    return true;
}

void Path::applyProperty(const QString & name, const QVariant & value)
{
    if (name == "style") {
        applyStyle(value.value<Uid>());
    } else {
        Entity::applyProperty(name, value);
    }
}

void Path::loadData(const QJsonObject & json)
{
    ConfigTransaction transaction(this);

    if (json.contains("style")) {
        const Uid styleId(json["style"].toString(), document());
        applyStyle(styleId);
    }

    PathData newData(document());
    newData.load(json);
    applyData(newData);
}

QJsonObject Path::saveData() const
{
    QJsonObject json = d->data.save();

    json["style"] = style()->uid().toString();

    return json;
}

Style* Path::style() const
{
    return d->styleUid.isValid() ? d->styleUid.entity<Style>() : d->style;
}

Uid Path::styleUid() const
{
    return d->styleUid;
}

void Path::setStyle(const Uid & styleUid)
{
    if (d->styleUid != styleUid) {
        changeProperty("style", QVariant::fromValue(styleUid));
    }
}

void Path::applyStyle(const Uid & styleUid)
{
    ConfigTransaction transaction(this);

    if (!d->styleUid.isValid()) {
        delete d->style;
        d->style = nullptr;
    } else {
        disconnect(d->styleUid.entity<Style>(), SIGNAL(changed()), this, SLOT(emitChangedIfNeeded()));
    }

    d->styleUid = styleUid;
    if (!styleUid.isValid()) {
        d->style = new Style();
        d->style->setParentStyle(document()->style()->uid());
    }

    connect(style(), SIGNAL(changed()), this, SLOT(emitChangedIfNeeded()));
}

const PathData & Path::data() const
{
    return d->data;
}

void Path::setData(const PathData & data)
{
    if (d->data != data) {
        document()->addUndoItem(new UndoSetPathData(uid(), data));
    }
}

void Path::applyData(const PathData & data)
{
    ConfigTransaction transaction(this);

    for (const auto & connection : d->nodeConnections) {
        disconnect(connection);
    }
    d->nodeConnections.clear();

    d->data = data;

    // follow all nodes; a node may be used several times
    std::vector<Node *> nodes;
    for (int i = 0; i < d->data.pointCount(); ++i) {
        Node * node = d->data.point(i).node();
        if (node && std::find(nodes.begin(), nodes.end(), node) == nodes.end()) {
            nodes.push_back(node);
            d->nodeConnections.push_back(connect(node, &ConfigObject::changed,
                                                 this, &ConfigObject::emitChangedIfNeeded));
        }
    }
}

}
}

// kate: indent-width 4; replace-tabs on;
