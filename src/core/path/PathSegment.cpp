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

#include "PathSegment.h"
#include "Document.h"

#include <QJsonArray>

#include <type_traits>

namespace tikz {
namespace core {

// segmentType() relies on the same order of the variant and the enum
template <tikz::SegmentType type, typename Segment>
constexpr bool isType = std::is_same_v<std::variant_alternative_t<static_cast<int>(type), PathSegment>, Segment>;

static_assert(isType<tikz::SegmentType::Line, LineSegment>);
static_assert(isType<tikz::SegmentType::HVLine, HVLineSegment>);
static_assert(isType<tikz::SegmentType::VHLine, VHLineSegment>);
static_assert(isType<tikz::SegmentType::BendCurve, BendSegment>);
static_assert(isType<tikz::SegmentType::InOutCurve, InOutSegment>);
static_assert(isType<tikz::SegmentType::BezierCurve, BezierSegment>);

tikz::SegmentType segmentType(const PathSegment & segment)
{
    return static_cast<tikz::SegmentType>(segment.index());
}

PathSegment createSegment(tikz::SegmentType type, const MetaPos & end)
{
    switch (type) {
        case tikz::SegmentType::Line: return LineSegment{end};
        case tikz::SegmentType::HVLine: return HVLineSegment{end};
        case tikz::SegmentType::VHLine: return VHLineSegment{end};
        case tikz::SegmentType::BendCurve: return BendSegment{end};
        case tikz::SegmentType::InOutCurve: return InOutSegment{end};
        case tikz::SegmentType::BezierCurve: return BezierSegment{tikz::Pos(), tikz::Pos(), end};
    }

    Q_ASSERT(false);
    return LineSegment{end};
}

const MetaPos & segmentEnd(const PathSegment & segment)
{
    return std::visit([](const auto & s) -> const MetaPos & { return s.end; }, segment);
}

void setSegmentEnd(PathSegment & segment, const MetaPos & end)
{
    std::visit([&end](auto & s) { s.end = end; }, segment);
}

static PathSegment loadSegment(const QJsonObject & json, Document * document)
{
    const auto type = tikz::toEnum<tikz::SegmentType>(json["type"].toString());
    PathSegment segment = createSegment(type, MetaPos(json["end"].toString(), document));

    std::visit(Overloaded {
        [](LineSegment &) {},
        [](HVLineSegment &) {},
        [](VHLineSegment &) {},
        [&json](BendSegment & s) {
            s.angle = json["angle"].toDouble(s.angle);
            s.looseness = json["looseness"].toDouble(s.looseness);
        },
        [&json](InOutSegment & s) {
            s.out = json["out"].toDouble(s.out);
            s.in = json["in"].toDouble(s.in);
            s.looseness = json["looseness"].toDouble(s.looseness);
        },
        [&json](BezierSegment & s) {
            s.control1 = tikz::Pos::fromString(json["control1"].toString());
            s.control2 = tikz::Pos::fromString(json["control2"].toString());
        }
    }, segment);

    return segment;
}

static QJsonObject saveSegment(const PathSegment & segment)
{
    QJsonObject json;
    json["type"] = tikz::toString(segmentType(segment));
    json["end"] = segmentEnd(segment).toString();

    std::visit(Overloaded {
        [](const LineSegment &) {},
        [](const HVLineSegment &) {},
        [](const VHLineSegment &) {},
        [&json](const BendSegment & s) {
            json["angle"] = s.angle;
            json["looseness"] = s.looseness;
        },
        [&json](const InOutSegment & s) {
            json["out"] = s.out;
            json["in"] = s.in;
            json["looseness"] = s.looseness;
        },
        [&json](const BezierSegment & s) {
            json["control1"] = s.control1.toString();
            json["control2"] = s.control2.toString();
        }
    }, segment);

    return json;
}

PathData::PathData(Document * document)
    : start(document)
{
}

int PathData::pointCount() const
{
    return static_cast<int>(segments.size()) + 1;
}

const MetaPos & PathData::point(int index) const
{
    Q_ASSERT(index >= 0 && index < pointCount());
    return index == 0 ? start : segmentEnd(segments[index - 1]);
}

void PathData::setPoint(int index, const MetaPos & pos)
{
    Q_ASSERT(index >= 0 && index < pointCount());
    if (index == 0) {
        start = pos;
    } else {
        setSegmentEnd(segments[index - 1], pos);
    }
}

void PathData::load(const QJsonObject & json)
{
    Document * document = start.document();

    segments.clear();
    if (json.contains("start")) {
        start = MetaPos(json["start"].toString(), document);
    }

    if (json.contains("segments")) {
        const QJsonArray array = json["segments"].toArray();
        for (const auto & value : array) {
            segments.push_back(loadSegment(value.toObject(), document));
        }
    } else if (json.contains("end")) {
        // old file: a single line
        segments.push_back(LineSegment{MetaPos(json["end"].toString(), document)});
    }

    closed = json["closed"].toBool();
}

QJsonObject PathData::save() const
{
    QJsonArray array;
    for (const auto & segment : segments) {
        array.append(saveSegment(segment));
    }

    QJsonObject json;
    json["start"] = start.toString();
    json["segments"] = array;
    json["closed"] = closed;
    return json;
}

bool operator==(const LineSegment & lhs, const LineSegment & rhs)
{
    return lhs.end == rhs.end;
}

bool operator==(const HVLineSegment & lhs, const HVLineSegment & rhs)
{
    return lhs.end == rhs.end;
}

bool operator==(const VHLineSegment & lhs, const VHLineSegment & rhs)
{
    return lhs.end == rhs.end;
}

bool operator==(const BendSegment & lhs, const BendSegment & rhs)
{
    return lhs.end == rhs.end && lhs.angle == rhs.angle && lhs.looseness == rhs.looseness;
}

bool operator==(const InOutSegment & lhs, const InOutSegment & rhs)
{
    return lhs.end == rhs.end && lhs.out == rhs.out && lhs.in == rhs.in && lhs.looseness == rhs.looseness;
}

bool operator==(const BezierSegment & lhs, const BezierSegment & rhs)
{
    return lhs.end == rhs.end && lhs.control1 == rhs.control1 && lhs.control2 == rhs.control2;
}

bool operator==(const PathData & lhs, const PathData & rhs)
{
    return lhs.start == rhs.start && lhs.closed == rhs.closed && lhs.segments == rhs.segments;
}

}
}

// kate: indent-width 4; replace-tabs on;
