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

#include "MetaPosPropertyManager.h"
#include "ValuePropertyManager.h"

#include <tikz/core/Document.h>

#include <climits>
#include <cmath>

namespace tikz {
namespace ui {

// shown digits of calculated positions
static constexpr int s_decimals = 4;

static tikz::Value rounded(const tikz::Value & value)
{
    const qreal factor = std::pow(10.0, s_decimals);
    return tikz::Value(std::round(value.value() * factor) / factor, value.unit());
}

MetaPosPropertyManager::MetaPosPropertyManager(QObject * parent)
    : QtStringPropertyManager(parent)
    , m_valueManager(new ValuePropertyManager(this))
{
    connect(m_valueManager, &ValuePropertyManager::valueChanged, this, [this](QtProperty * changed) {
        if (m_updating) {
            return;
        }
        for (auto it = m_subProperties.cbegin(); it != m_subProperties.cend(); ++it) {
            const auto [x, y] = it.value();
            if (changed == x || changed == y) {
                Q_EMIT posChanged(it.key(), tikz::Pos(m_valueManager->value(x), m_valueManager->value(y)));
                return;
            }
        }
    });
}

MetaPosPropertyManager::~MetaPosPropertyManager()
{
    // calls uninitializeProperty(), which the base class cannot do anymore
    clear();
}

ValuePropertyManager * MetaPosPropertyManager::valueManager() const
{
    return m_valueManager;
}

void MetaPosPropertyManager::setMetaPos(QtProperty * property, const std::optional<tikz::core::MetaPos> & pos)
{
    const auto [x, y] = m_subProperties.value(property);
    const bool isAttached = pos && pos->node();

    tikz::Pos xy;
    if (isAttached) {
        // calculated from the node
        xy = pos->pos().convertTo(pos->document()->preferredUnit());
        xy = tikz::Pos(rounded(xy.x()), rounded(xy.y()));
    } else if (pos) {
        xy = pos->pos();
    }

    m_updating = true;
    m_valueManager->setValue(x, xy.x());
    m_valueManager->setValue(y, xy.y());
    m_updating = false;
    setValue(property, pos ? pos->toTikz() : QString());

    property->setEnabled(pos.has_value());
    x->setEnabled(pos && !isAttached);
    y->setEnabled(pos && !isAttached);
}

void MetaPosPropertyManager::initializeProperty(QtProperty * property)
{
    QtStringPropertyManager::initializeProperty(property);

    const SubProperties sub = {m_valueManager->addProperty("x"), m_valueManager->addProperty("y")};
    for (QtProperty * value : {sub.x, sub.y}) {
        // the default minimum is 0
        m_valueManager->setMinimum(value, tikz::Value(-INT_MAX, tikz::Unit::Millimeter));
        m_valueManager->setDecimals(value, s_decimals);
        property->addSubProperty(value);
    }
    m_subProperties.insert(property, sub);
}

void MetaPosPropertyManager::uninitializeProperty(QtProperty * property)
{
    const auto [x, y] = m_subProperties.take(property);
    delete x;
    delete y;

    QtStringPropertyManager::uninitializeProperty(property);
}

}
}

// kate: indent-width 4; replace-tabs on;
