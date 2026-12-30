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

#include "ShapeParser.h"

#include <tikz/core/MetaPos.h>
#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/Pos.h>
#include <tikz/core/Style.h>
#include <tikz/core/Value.h>

#include <tikz/ui/Document.h>
#include <tikz/ui/Editor.h>
#include <tikz/ui/NodeItem.h>

#include <QColor>
#include <QFile>
#include <QMetaEnum>
#include <QMetaProperty>
#include <QRegularExpression>
#include <QTextStream>

// The conversion functions return an invalid QVariant, if the text is not valid.
// They check the text first, since e.g. Value::fromString() and toEnum() assert.

static QVariant toValue(const QString & text)
{
    static const QRegularExpression re("^[-+]?(\\d+\\.?\\d*|\\.\\d+)\\s*(pt|mm|cm|in)$");
    return re.match(text).hasMatch() ? QVariant::fromValue(tikz::Value::fromString(text)) : QVariant();
}

static QVariant toPos(const QString & text)
{
    static const QRegularExpression re("^\\(([^,()]+),([^,()]+)\\)$");
    const auto match = re.match(text);
    const QVariant x = toValue(match.captured(1).trimmed());
    const QVariant y = toValue(match.captured(2).trimmed());
    if (!x.isValid() || !y.isValid()) {
        return QVariant();
    }
    return QVariant::fromValue(tikz::Pos(x.value<tikz::Value>(), y.value<tikz::Value>()));
}

template <typename T>
static QVariant enumFromTikz(const QString & text)
{
    const auto metaEnum = QMetaEnum::fromType<T>();
    for (int i = 0; i < metaEnum.keyCount(); ++i) {
        const T value = static_cast<T>(metaEnum.value(i));
        if (tikz::toString(value) == text) {
            return QVariant::fromValue(value);
        }
    }
    return QVariant();
}

static QVariant toVariant(QMetaType type, const QString & text)
{
    if (type == QMetaType::fromType<QString>()) {
        return text;
    } else if (type == QMetaType::fromType<bool>()) {
        return text == "true" ? QVariant(true) : text == "false" ? QVariant(false) : QVariant();
    } else if (type == QMetaType::fromType<qreal>()) {
        bool ok = false;
        const qreal number = text.toDouble(&ok);
        return ok ? QVariant(number) : QVariant();
    } else if (type == QMetaType::fromType<QColor>()) {
        const QColor color(text);
        return color.isValid() ? QVariant(color) : QVariant();
    } else if (type == QMetaType::fromType<tikz::Value>()) {
        return toValue(text);
    } else if (type == QMetaType::fromType<tikz::Pos>()) {
        return toPos(text);
    } else if (type == QMetaType::fromType<tikz::Shape>()) {
        return enumFromTikz<tikz::Shape>(text);
    } else if (type == QMetaType::fromType<tikz::PenStyle>()) {
        return enumFromTikz<tikz::PenStyle>(text);
    } else if (type == QMetaType::fromType<tikz::Arrow>()) {
        return enumFromTikz<tikz::Arrow>(text);
    } else if (type == QMetaType::fromType<tikz::TextAlignment>()) {
        return enumFromTikz<tikz::TextAlignment>(text);
    }
    return QVariant();
}

std::unique_ptr<tikz::ui::Document> ShapeParser::parse(const QString & fileName)
{
    m_nodes.clear();
    m_entity = nullptr;
    m_style = nullptr;
    m_error.clear();

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = fileName + ": " + file.errorString();
        return nullptr;
    }

    std::unique_ptr<tikz::ui::Document> doc(tikz::ui::Editor::instance()->createDocument(nullptr));
    m_doc = doc.get();

    QTextStream stream(&file);
    for (int lineNumber = 1; !stream.atEnd(); ++lineNumber) {
        const QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }

        if (!parseLine(line)) {
            m_error = QString("%1:%2: %3").arg(fileName).arg(lineNumber).arg(m_error);
            return nullptr;
        }
    }

    return doc;
}

QString ShapeParser::errorString() const
{
    return m_error;
}

bool ShapeParser::fail(const QString & error)
{
    m_error = error;
    return false;
}

bool ShapeParser::parseLine(const QString & line)
{
    // properties first, since e.g. the text of a node may contain anything
    static const QRegularExpression property("^(\\w+)\\s*=\\s*(.*)$");
    const auto match = property.match(line);
    if (match.hasMatch()) {
        return parseProperty(match.captured(1), match.captured(2));
    }

    if (line == "document") {
        m_entity = nullptr;
        m_style = m_doc->style();
        return true;
    } else if (line.startsWith("node ")) {
        return parseNode(line.mid(5).trimmed());
    } else if (line.startsWith("edge ")) {
        return parseEdge(line.mid(5).trimmed());
    } else if (line.startsWith("path ")) {
        return parsePath(line.mid(5).trimmed());
    }

    return fail(QString("Expected 'document', 'node', 'edge', 'path' or 'key = value', got '%1'").arg(line));
}

bool ShapeParser::parseNode(const QString & name)
{
    auto node = m_doc->createNode();
    QString error;
    if (!m_doc->renameEntity(node->uid(), name, &error)) {
        return fail(QString("Invalid node name '%1': %2").arg(name, error));
    }

    m_nodes.insert(name, node);
    m_entity = node;
    m_style = node->style();
    return true;
}

bool ShapeParser::parseEdge(const QString & definition)
{
    const QStringList ends = definition.split("->");
    if (ends.size() != 2) {
        return fail("Expected 'edge start -> end'");
    }

    tikz::core::PathData data(m_doc);
    tikz::core::MetaPos end(m_doc);
    if (!parsePosition(ends[0].trimmed(), data.start) || !parsePosition(ends[1].trimmed(), end)) {
        return false;
    }
    data.segments.push_back(tikz::core::LineSegment{end});
    createPath(data);
    return true;
}

static bool toNumber(const QString & text, qreal * number)
{
    bool ok = false;
    *number = text.toDouble(&ok);
    return ok;
}

bool ShapeParser::parsePath(const QString & definition)
{
    using namespace tikz::core;

    // All connections: -- -| |- to[...] and '.. controls +(...) and +(...) ..'
    static const QRegularExpression connection(
        "--|-\\||\\|-|to\\[([^\\]]*)\\]"
        "|\\.\\.\\s*controls\\s*\\+(\\([^()]*\\))\\s*and\\s*\\+(\\([^()]*\\))\\s*\\.\\.");

    PathData data(m_doc);
    auto match = connection.match(definition);
    if (!match.hasMatch()) {
        return fail("Expected 'path start -- end'");
    }
    if (!parsePosition(definition.left(match.capturedStart()).trimmed(), data.start)) {
        return false;
    }

    while (match.hasMatch()) {
        const auto next = connection.match(definition, match.capturedEnd());
        const int length = next.hasMatch() ? next.capturedStart() - match.capturedEnd() : -1;
        const QString endText = definition.mid(match.capturedEnd(), length).trimmed();
        const QString type = match.captured();

        if (endText == "cycle") {
            if (type != "--" || next.hasMatch()) {
                return fail("Expected '-- cycle' at the end of the path");
            }
            data.closed = true;
            break;
        }

        MetaPos end(m_doc);
        if (!parsePosition(endText, end)) {
            return false;
        }

        if (type == "--") {
            data.segments.push_back(LineSegment{end});
        } else if (type == "-|") {
            data.segments.push_back(HVLineSegment{end});
        } else if (type == "|-") {
            data.segments.push_back(VHLineSegment{end});
        } else if (type.startsWith("to")) {
            BendSegment bend{end};
            InOutSegment inOut{end};
            bool isBend = false;
            const QStringList options = match.captured(1).split(',');
            for (const QString & option : options) {
                const QString key = option.section('=', 0, 0).trimmed();
                qreal value = 0;
                if (!toNumber(option.section('=', 1).trimmed(), &value)) {
                    return fail(QString("Invalid option '%1'").arg(option.trimmed()));
                }
                if (key == "bend left" || key == "bend right") {
                    isBend = true;
                    bend.angle = key == "bend left" ? value : -value;
                } else if (key == "out") {
                    inOut.out = value;
                } else if (key == "in") {
                    inOut.in = value;
                } else if (key == "looseness") {
                    bend.looseness = value;
                    inOut.looseness = value;
                } else {
                    return fail(QString("Unknown option '%1'").arg(key));
                }
            }
            data.segments.push_back(isBend ? PathSegment(bend) : PathSegment(inOut));
        } else {
            const QVariant control1 = toPos(match.captured(2));
            const QVariant control2 = toPos(match.captured(3));
            if (!control1.isValid() || !control2.isValid()) {
                return fail(QString("Invalid control points '%1'").arg(type));
            }
            data.segments.push_back(BezierSegment{control1.value<tikz::Pos>(), control2.value<tikz::Pos>(), end});
        }
        match = next;
    }

    createPath(data);
    return true;
}

bool ShapeParser::parsePosition(const QString & text, tikz::core::MetaPos & metaPos)
{
    // either a coordinate...
    if (text.startsWith('(')) {
        const QVariant pos = toPos(text);
        if (!pos.isValid()) {
            return fail(QString("Invalid position '%1'").arg(text));
        }
        metaPos.setPos(pos.value<tikz::Pos>());
        return true;
    }

    // ... or a node with an optional anchor
    const QString name = text.section('.', 0, 0);
    const QString anchor = text.section('.', 1);
    auto node = m_nodes.value(name);
    if (!node) {
        return fail(QString("Unknown node '%1'").arg(name));
    }
    for (auto item : m_doc->nodeItems()) {
        if (item->node() == node && !item->supportedAnchors().contains(anchor)) {
            return fail(QString("Unknown anchor '%1' of node '%2'").arg(anchor, name));
        }
    }
    metaPos.setNode(node);
    metaPos.setAnchor(anchor);
    return true;
}

void ShapeParser::createPath(const tikz::core::PathData & data)
{
    auto path = m_doc->createPath();
    path->setData(data);
    m_entity = nullptr;
    m_style = path->style();
}

bool ShapeParser::parseProperty(const QString & key, const QString & value)
{
    if (!m_style) {
        return fail(QString("Property '%1' outside of 'document', 'node', 'edge' or 'path'").arg(key));
    }

    // these are set by the parser itself
    if (key != "uid" && key != "style" && key != "objectName" && key != "parentStyle") {
        for (QObject * object : {static_cast<QObject *>(m_entity), static_cast<QObject *>(m_style)}) {
            const int index = object ? object->metaObject()->indexOfProperty(key.toLatin1().constData()) : -1;
            if (index < 0) {
                continue;
            }

            const auto property = object->metaObject()->property(index);
            const QVariant variant = toVariant(property.metaType(), value);
            if (!variant.isValid() || !property.write(object, variant)) {
                return fail(QString("Invalid value '%1' for property '%2'").arg(value, key));
            }
            return true;
        }
    }

    return fail(QString("Unknown property '%1'").arg(key));
}

// kate: indent-width 4; replace-tabs on;
