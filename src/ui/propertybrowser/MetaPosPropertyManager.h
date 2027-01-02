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

#ifndef TIKZ_UI_META_POS_PROPERTY_MANAGER_H
#define TIKZ_UI_META_POS_PROPERTY_MANAGER_H

#include <tikz/core/MetaPos.h>

#include <qtpropertymanager.h>

#include <QHash>

#include <optional>

namespace tikz {
namespace ui {

class ValuePropertyManager;

/**
 * Property manager for positions.
 *
 * A property shows the position in TikZ syntax, e.g. "(3cm, 2cm)" or "(n1.north)".
 * In addition, it has the sub-properties "x" and "y".
 *
 * If the user enters a text, valueChanged() is emitted. If the user changes x or
 * y, posChanged() is emitted. In both cases, call setMetaPos() afterwards to show
 * the new position, or the old one if the text is invalid.
 */
class MetaPosPropertyManager : public QtStringPropertyManager
{
    Q_OBJECT

public:
    explicit MetaPosPropertyManager(QObject * parent = nullptr);
    ~MetaPosPropertyManager();

    /**
     * Returns the manager of the sub-properties, needed to set its editor factory.
     */
    ValuePropertyManager * valueManager() const;

    /**
     * Show @p pos. Without a position, @p property is empty and disabled.
     * If @p pos is attached to a node, x and y are disabled, since changing them
     * would detach it from the node.
     */
    void setMetaPos(QtProperty * property, const std::optional<tikz::core::MetaPos> & pos);

Q_SIGNALS:
    /**
     * This signal is emitted whenever the user changes x or y.
     */
    void posChanged(QtProperty * property, const tikz::Pos & pos);

protected:
    void initializeProperty(QtProperty * property) override;
    void uninitializeProperty(QtProperty * property) override;

private:
    struct SubProperties
    {
        QtProperty * x;
        QtProperty * y;
    };

    ValuePropertyManager * m_valueManager;
    QHash<QtProperty *, SubProperties> m_subProperties;
    // true, while setMetaPos() changes x and y
    bool m_updating = false;
};

}
}

#endif // TIKZ_UI_META_POS_PROPERTY_MANAGER_H

// kate: indent-width 4; replace-tabs on;
