/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2013-2018 Dominik Haumann <dhaumann@kde.org>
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

#include "Style.h"

#include "Document.h"
#include "Visitor.h"

#include <QMetaProperty>
#include <QVariant>

#include <algorithm>
#include <iterator>

namespace tikz {
namespace core {

/**
 * Index of all properties that can be set or unset.
 */
enum StyleKey
{
    PenStyleKey,
    LineWidthKey,
    DoubleLineKey,
    InnerLineWidthKey,
    PenOpacityKey,
    FillOpacityKey,
    PenColorKey,
    InnerLineColorKey,
    FillColorKey,
    RotationKey,

    // path properties
    RadiusXKey,
    RadiusYKey,
    ArrowTailKey,
    ArrowHeadKey,
    ShortenStartKey,
    ShortenEndKey,

    // node properties
    TextAlignKey,
    TextOpacityKey,
    ShapeKey,
    InnerSepKey,
    OuterSepKey,
    MinimumHeightKey,
    MinimumWidthKey,

    StyleKeyCount
};

// Names in the order of StyleKey. They have to match the Q_PROPERTY names.
static constexpr const char * s_names[] = {
    "penStyle",
    "lineWidth",
    "doubleLine",
    "innerLineWidth",
    "penOpacity",
    "fillOpacity",
    "penColor",
    "innerLineColor",
    "fillColor",
    "rotation",

    // path properties
    "radiusX",
    "radiusY",
    "arrowTail",
    "arrowHead",
    "shortenStart",
    "shortenEnd",

    // node properties
    "textAlign",
    "textOpacity",
    "shape",
    "innerSep",
    "outerSep",
    "minimumHeight",
    "minimumWidth",
};
static_assert(std::size(s_names) == StyleKeyCount);

/**
 * Returns the StyleKey of the property @p name, or -1 if there is none.
 */
static int styleKey(const QString & name)
{
    const auto it = std::find_if(std::begin(s_names), std::end(s_names),
                                 [&name](const char * n) { return name == QLatin1String(n); });
    return it != std::end(s_names) ? std::distance(std::begin(s_names), it) : -1;
}

// TikZ uses 0.3333em. This is the value for the font size \small, see TexGenerator.
static constexpr tikz::Value s_defaultInnerSep = 3.08298_pt;

/**
 * Private data and helper functions of class Style.
 */
class StylePrivate
{
public:
    // parent / child hierarchy
    Uid parentStyle;
    QVector<Uid> children;

    // values of all properties, invalid if the property is not set
    QVariant values[StyleKeyCount];

    /**
     * Returns true, if this style has an own value for @p key.
     */
    bool isSet(StyleKey key) const
    {
        return values[key].isValid();
    }

    /**
     * Returns the own value of @p key. If it is not set, returns the value of the
     * closest parent style that has one, otherwise @p defaultValue.
     */
    template <typename T>
    T value(StyleKey key, const T & defaultValue) const
    {
        for (const StylePrivate * style = this; style; style = style->parent()) {
            if (style->isSet(key)) {
                return style->values[key].value<T>();
            }
        }
        return defaultValue;
    }

    const StylePrivate * parent() const
    {
        const auto style = parentStyle.entity<Style>();
        return style ? style->d.get() : nullptr;
    }
};

Style::Style()
    : Entity()
    , d(new StylePrivate())
{
}

Style::Style(const Uid & uid)
    : Entity(uid)
    , d(new StylePrivate())
{
}

Style::~Style()
{
    // unregister all child styles
    for (const Uid & styleUid : std::as_const(d->children)) {
        styleUid.entity<Style>()->applyParentStyle(d->parentStyle);
    }
    Q_ASSERT(d->children.size() == 0);

    // avoid unnecessary propagation of the changed() signal
    disconnect(this, SIGNAL(changed()), nullptr, nullptr);

    // now: remove from parent's child list, if needed
    applyParentStyle(Uid());
}

tikz::EntityType Style::entityType() const
{
    return EntityType::Style;
}

bool Style::accept(Visitor & visitor)
{
    visitor.visit(this);
    return true;
}

void Style::applyProperty(const QString & name, const QVariant & value)
{
    if (name == "parentStyle") {
        applyParentStyle(value.value<Uid>());
        return;
    }

    const int key = styleKey(name);
    if (key < 0) {
        Entity::applyProperty(name, value);
        return;
    }

    // always store the type of the property, e.g. an enum instead of an int
    QVariant newValue = value;
    if (value.isValid()) {
        const int index = staticMetaObject.indexOfProperty(s_names[key]);
        const bool ok = newValue.convert(staticMetaObject.property(index).metaType());
        Q_ASSERT(ok);
        if (!ok) {
            return;
        }
    }

    ConfigTransaction transaction(this);
    d->values[key] = newValue;
}

QVariant Style::rawProperty(const QString & name) const
{
    const int key = styleKey(name);
    return key < 0 ? Entity::rawProperty(name) : d->values[key];
}

void Style::setValue(int key, const QVariant & value)
{
    if (d->values[key] != value) {
        changeProperty(s_names[key], value);
    }
}

void Style::loadData(const QJsonObject & json)
{
    ConfigTransaction transaction(this);

    if (json.contains("parentStyle")) {
        d->parentStyle = Uid(json["parentStyle"].toString(), document());
    }

    if (json.contains("penColor")) {
        d->values[PenColorKey] = QVariant::fromValue(QColor(json["penColor"].toString()));
    }

    if (json.contains("fillColor")) {
        d->values[FillColorKey] = QVariant::fromValue(QColor(json["fillColor"].toString()));
    }

    if (json.contains("penOpacity")) {
        d->values[PenOpacityKey] = json["penOpacity"].toDouble();
    }

    if (json.contains("fillOpacity")) {
        d->values[FillOpacityKey] = json["fillOpacity"].toDouble();
    }

    if (json.contains("penStyle")) {
        d->values[PenStyleKey] = QVariant::fromValue(toEnum<PenStyle>(json["penStyle"].toString()));
    }

    if (json.contains("lineWidth")) {
        d->values[LineWidthKey] = QVariant::fromValue(Value::fromString(json["lineWidth"].toString()));
    }
    // FIXME line type, inner line type?

    if (json.contains("doubleLine")) {
        d->values[DoubleLineKey] = json["doubleLine"].toBool();
    }

    if (json.contains("innerLineWidth")) {
        d->values[InnerLineWidthKey] = QVariant::fromValue(Value::fromString(json["innerLineWidth"].toString()));
    }

    if (json.contains("innerLineColor")) {
        d->values[InnerLineColorKey] = QVariant::fromValue(QColor(json["innerLineColor"].toString()));
    }

    if (json.contains("rotation")) {
        d->values[RotationKey] = json["rotation"].toDouble();
    }

    if (json.contains("radiusX")) {
        d->values[RadiusXKey] = QVariant::fromValue(tikz::Value::fromString(json["radiusX"].toString()));
    }

    if (json.contains("radiusY")) {
        d->values[RadiusYKey] = QVariant::fromValue(tikz::Value::fromString(json["radiusY"].toString()));
    }

    if (json.contains("arrowTail")) {
        d->values[ArrowTailKey] = QVariant::fromValue(toEnum<Arrow>(json["arrowTail"].toString()));
    }

    if (json.contains("arrowHead")) {
        d->values[ArrowHeadKey] = QVariant::fromValue(toEnum<Arrow>(json["arrowHead"].toString()));
    }

    if (json.contains("shortenStart")) {
        d->values[ShortenStartKey] = QVariant::fromValue(tikz::Value::fromString(json["shortenStart"].toString()));
    }

    if (json.contains("shortenEnd")) {
        d->values[ShortenEndKey] = QVariant::fromValue(tikz::Value::fromString(json["shortenEnd"].toString()));
    }

    if (json.contains("textAlign")) {
        d->values[TextAlignKey] = QVariant::fromValue(toEnum<TextAlignment>(json["textAlign"].toString()));
    }

    if (json.contains("textOpacity")) {
        d->values[TextOpacityKey] = json["textOpacity"].toDouble();
    }

    if (json.contains("shape")) {
        d->values[ShapeKey] = QVariant::fromValue(toEnum<Shape>(json["shape"].toString()));
    }

    if (json.contains("minimumWidth")) {
        d->values[MinimumWidthKey] = QVariant::fromValue(tikz::Value::fromString(json["minimumWidth"].toString()));
    }

    if (json.contains("minimumHeight")) {
        d->values[MinimumHeightKey] = QVariant::fromValue(tikz::Value::fromString(json["minimumHeight"].toString()));
    }

    if (json.contains("innerSep")) {
        d->values[InnerSepKey] = QVariant::fromValue(tikz::Value::fromString(json["innerSep"].toString()));
    }

    if (json.contains("outerSep")) {
        d->values[OuterSepKey] = QVariant::fromValue(tikz::Value::fromString(json["outerSep"].toString()));
    }
}

QJsonObject Style::saveData() const
{
    QJsonObject json = Entity::saveData();

    json["parentStyle"] = parentStyle().isValid() ? parentStyle().entity<Style>()->uid().toString() : Uid().toString();

    if (penColorSet()) {
        json["penColor"] = penColor().name();
    }

    if (fillColorSet()) {
        json["fillColor"] = fillColor().name();
    }

    if (penOpacitySet()) {
        json["penOpacity"] = penOpacity();
    }

    if (fillOpacitySet()) {
        json["fillOpacity"] = fillOpacity();
    }

    if (penStyleSet()) {
        json["penStyle"] = toString(penStyle());
    }

    if (lineWidthSet()) {
        json["lineWidth"] = lineWidth().toString();
    }

    // FIXME line type

    if (doubleLineSet()) {
        json["doubleLine"] = doubleLine();
    }

    if (innerLineWidthSet()) {
        json["innerLineWidth"] = innerLineWidth().toString();
    }

    if (innerLineColorSet()) {
        json["innerLineColor"] = innerLineColor().name();
    }

    if (rotationSet()) {
        json["rotation"] = rotation();
    }

    if (radiusXSet()) {
        json["radiusX"] = radiusX().toString();
    }

    if (radiusYSet()) {
        json["radiusY"] = radiusY().toString();
    }

    if (arrowTailSet()) {
        json["arrowTail"] = toString(arrowTail());
    }

    if (arrowHeadSet()) {
        json["arrowHead"] = toString(arrowHead());
    }

    if (shortenStartSet()) {
        json["shortenStart"] = shortenStart().toString();
    }

    if (shortenEndSet()) {
        json["shortenEnd"] = shortenEnd().toString();
    }

    if (textAlignSet()) {
        json["textAlign"] = toString(textAlign());
    }

    if (textOpacitySet()) {
        json["textOpacity"] = textOpacity();
    }

    if (shapeSet()) {
        json["shape"] = toString(shape());
    }

    if (minimumWidthSet()) {
        json["minimumWidth"] = minimumWidth().toString();
    }

    if (minimumHeightSet()) {
        json["minimumHeight"] = minimumHeight().toString();
    }

    if (innerSepSet()) {
        json["innerSep"] = innerSep().toString();
    }

    if (outerSepSet()) {
        json["outerSep"] = outerSep().toString();
    }

    return json;
}

Uid Style::parentStyle() const
{
    return d->parentStyle;
}

void Style::setParentStyle(const Uid & parentUid)
{
    if (uid().isValid() && d->parentStyle != parentUid) {
        changeProperty("parentStyle", QVariant::fromValue(parentUid));
    }
}

void Style::applyParentStyle(const Uid & parentUid)
{
    if (!uid().isValid()) {
        return;
    }

    if (d->parentStyle != parentUid) {
        ConfigTransaction transaction(this);
        if (d->parentStyle.isValid()) {
            // disconnect all signals (e.g. changed())
            disconnect(d->parentStyle.entity(), nullptr, this, nullptr);

            // remove this in old parent's children list
            Q_ASSERT(d->parentStyle.entity<Style>()->d->children.contains(uid()));
            d->parentStyle.entity<Style>()->d->children.remove(d->parentStyle.entity<Style>()->d->children.indexOf(uid()));
        }
        d->parentStyle = parentUid;
        if (d->parentStyle.isValid()) {
            // forward changed() signal
            connect(d->parentStyle.entity(), SIGNAL(changed()), this, SIGNAL(changed()));

            // insert us into the new parent's children list
            Q_ASSERT(! d->parentStyle.entity<Style>()->d->children.contains(uid()));
            d->parentStyle.entity<Style>()->d->children.append(uid());
        }
    }
}

bool Style::hasChildStyles() const
{
    return d->children.size() > 0;
}

PenStyle Style::penStyle() const
{
    return d->value<PenStyle>(PenStyleKey, PenStyle::SolidLine);
}

bool Style::penStyleSet() const
{
    return d->isSet(PenStyleKey);
}

void Style::setPenStyle(tikz::PenStyle style)
{
    setValue(PenStyleKey, QVariant::fromValue(style));
}

void Style::unsetPenStyle()
{
    setValue(PenStyleKey, QVariant());
}

tikz::Value Style::penWidth() const
{
    if (!doubleLine()) {
        return lineWidth();
    } else {
        const Value width = lineWidth();
        const Value innerWidth = innerLineWidth();
        return 2.0 * width + innerWidth;
    }
}

bool Style::lineWidthSet() const
{
    return d->isSet(LineWidthKey);
}

void Style::setLineWidth(const tikz::Value & width)
{
    setValue(LineWidthKey, QVariant::fromValue(width));
}

tikz::Value Style::lineWidth() const
{
    return d->value<Value>(LineWidthKey, Value::semiThick());
}

void Style::unsetLineWidth()
{
    setValue(LineWidthKey, QVariant());
}

bool Style::doubleLine() const
{
    return d->value<bool>(DoubleLineKey, false);
}

bool Style::doubleLineSet() const
{
    return d->isSet(DoubleLineKey);
}

void Style::setDoubleLine(bool enabled)
{
    setValue(DoubleLineKey, QVariant::fromValue(enabled));
}

void Style::unsetDoubleLine()
{
    setValue(DoubleLineKey, QVariant());
}

tikz::Value Style::innerLineWidth() const
{
    if (d->isSet(InnerLineWidthKey)) {
        return d->values[InnerLineWidthKey].value<Value>();
    }

    // the inner line width of the parent only matters, if it has double lines
    const auto parent = parentStyle().entity<Style>();
    return parent && parent->doubleLine() ? parent->innerLineWidth() : Value::semiThick();
}

bool Style::innerLineWidthSet() const
{
    return d->isSet(InnerLineWidthKey);
}

void Style::setInnerLineWidth(const tikz::Value & width)
{
    setValue(InnerLineWidthKey, QVariant::fromValue(width));
}

void Style::unsetInnerLineWidth()
{
    setValue(InnerLineWidthKey, QVariant());
}

qreal Style::penOpacity() const
{
    return d->value<qreal>(PenOpacityKey, 1.0);
}

void Style::setPenOpacity(qreal opacity)
{
    setValue(PenOpacityKey, QVariant::fromValue(opacity));
}

bool Style::penOpacitySet() const
{
    return d->isSet(PenOpacityKey);
}

void Style::unsetPenOpacity()
{
    setValue(PenOpacityKey, QVariant());
}

qreal Style::fillOpacity() const
{
    return d->value<qreal>(FillOpacityKey, 1.0);
}

bool Style::fillOpacitySet() const
{
    return d->isSet(FillOpacityKey);
}

void Style::setFillOpacity(qreal opacity)
{
    setValue(FillOpacityKey, QVariant::fromValue(opacity));
}

void Style::unsetFillOpacity()
{
    setValue(FillOpacityKey, QVariant());
}

QColor Style::penColor() const
{
    return d->value<QColor>(PenColorKey, Qt::black);
}

bool Style::penColorSet() const
{
    return d->isSet(PenColorKey);
}

QColor Style::innerLineColor() const
{
    return d->value<QColor>(InnerLineColorKey, Qt::white);
}

bool Style::innerLineColorSet() const
{
    return d->isSet(InnerLineColorKey);
}

QColor Style::fillColor() const
{
    return d->value<QColor>(FillColorKey, Qt::transparent);
}

bool Style::fillColorSet() const
{
    return d->isSet(FillColorKey);
}

void Style::setPenColor(const QColor & color)
{
    setValue(PenColorKey, QVariant::fromValue(color));
}

void Style::unsetPenColor()
{
    setValue(PenColorKey, QVariant());
}

void Style::setInnerLineColor(const QColor & color)
{
    setValue(InnerLineColorKey, QVariant::fromValue(color));
}

void Style::unsetInnerLineColor()
{
    setValue(InnerLineColorKey, QVariant());
}

void Style::setFillColor(const QColor & color)
{
    setValue(FillColorKey, QVariant::fromValue(color));
}

void Style::unsetFillColor()
{
    setValue(FillColorKey, QVariant());
}

qreal Style::rotation() const
{
    return d->value<qreal>(RotationKey, 0.0);
}

bool Style::rotationSet() const
{
    return d->isSet(RotationKey);
}

void Style::setRotation(qreal angle)
{
    setValue(RotationKey, QVariant::fromValue(angle));
}

void Style::unsetRotation()
{
    setValue(RotationKey, QVariant());
}

tikz::Value Style::radiusX() const
{
    return d->value<Value>(RadiusXKey, 0.0_cm);
}

tikz::Value Style::radiusY() const
{
    return d->value<Value>(RadiusYKey, 0.0_cm);
}

bool Style::radiusXSet() const
{
    return d->isSet(RadiusXKey);
}

bool Style::radiusYSet() const
{
    return d->isSet(RadiusYKey);
}

void Style::setRadiusX(const tikz::Value & xradius)
{
    setValue(RadiusXKey, QVariant::fromValue(xradius));
}

void Style::setRadiusY(const tikz::Value & yradius)
{
    setValue(RadiusYKey, QVariant::fromValue(yradius));
}

void Style::unsetRadiusX()
{
    setValue(RadiusXKey, QVariant());
}

void Style::unsetRadiusY()
{
    setValue(RadiusYKey, QVariant());
}

Arrow Style::arrowTail() const
{
    return d->value<Arrow>(ArrowTailKey, Arrow::NoArrow);
}

bool Style::arrowTailSet() const
{
    return d->isSet(ArrowTailKey);
}

Arrow Style::arrowHead() const
{
    return d->value<Arrow>(ArrowHeadKey, Arrow::NoArrow);
}

bool Style::arrowHeadSet() const
{
    return d->isSet(ArrowHeadKey);
}

void Style::setArrowTail(tikz::Arrow tail)
{
    setValue(ArrowTailKey, QVariant::fromValue(tail));
}

void Style::setArrowHead(tikz::Arrow head)
{
    setValue(ArrowHeadKey, QVariant::fromValue(head));
}

void Style::unsetArrowTail()
{
    setValue(ArrowTailKey, QVariant());
}

void Style::unsetArrowHead()
{
    setValue(ArrowHeadKey, QVariant());
}

tikz::Value Style::shortenStart() const
{
    return d->value<Value>(ShortenStartKey, 0.0_cm);
}

bool Style::shortenStartSet() const
{
    return d->isSet(ShortenStartKey);
}

tikz::Value Style::shortenEnd() const
{
    return d->value<Value>(ShortenEndKey, 0.0_cm);
}

bool Style::shortenEndSet() const
{
    return d->isSet(ShortenEndKey);
}

void Style::setShortenStart(const tikz::Value & shorten)
{
    setValue(ShortenStartKey, QVariant::fromValue(shorten));
}

void Style::setShortenEnd(const tikz::Value & shorten)
{
    setValue(ShortenEndKey, QVariant::fromValue(shorten));
}

void Style::unsetShortenStart()
{
    setValue(ShortenStartKey, QVariant());
}

void Style::unsetShortenEnd()
{
    setValue(ShortenEndKey, QVariant());
}

TextAlignment Style::textAlign() const
{
    return d->value<TextAlignment>(TextAlignKey, TextAlignment::AlignCenter);
}

bool Style::textAlignSet() const
{
    return d->isSet(TextAlignKey);
}

void Style::setTextAlign(tikz::TextAlignment align)
{
    setValue(TextAlignKey, QVariant::fromValue(align));
}

void Style::unsetTextAlign()
{
    setValue(TextAlignKey, QVariant());
}

qreal Style::textOpacity() const
{
    // same as TikZ: an inherited text opacity has precedence over the own fill opacity
    return d->value<qreal>(TextOpacityKey, fillOpacity());
}

bool Style::textOpacitySet() const
{
    return d->isSet(TextOpacityKey);
}

void Style::setTextOpacity(qreal opacity)
{
    setValue(TextOpacityKey, QVariant::fromValue(opacity));
}

void Style::unsetTextOpacity()
{
    setValue(TextOpacityKey, QVariant());
}

Shape Style::shape() const
{
    return d->value<Shape>(ShapeKey, Shape::ShapeRectangle);
}

bool Style::shapeSet() const
{
    return d->isSet(ShapeKey);
}

void Style::setShape(tikz::Shape shape)
{
    setValue(ShapeKey, QVariant::fromValue(shape));
}

void Style::unsetShape()
{
    setValue(ShapeKey, QVariant());
}

void Style::setInnerSep(const tikz::Value & sep)
{
    setValue(InnerSepKey, QVariant::fromValue(sep));
}

bool Style::innerSepSet() const
{
    return d->isSet(InnerSepKey);
}

tikz::Value Style::innerSep() const
{
    return d->value<Value>(InnerSepKey, s_defaultInnerSep);
}

void Style::setOuterSep(const tikz::Value & sep)
{
    setValue(OuterSepKey, QVariant::fromValue(sep));
}

bool Style::outerSepSet() const
{
    return d->isSet(OuterSepKey);
}

tikz::Value Style::outerSep() const
{
    // not inherited, same as TikZ: for double lines, this is the width of one line only
    return d->isSet(OuterSepKey) ? d->values[OuterSepKey].value<Value>() : 0.5 * lineWidth();
}

void Style::unsetInnerSep()
{
    setValue(InnerSepKey, QVariant());
}

void Style::unsetOuterSep()
{
    setValue(OuterSepKey, QVariant());
}

tikz::Value Style::minimumHeight() const
{
    return d->value<Value>(MinimumHeightKey, 0.0_cm);
}

bool Style::minimumHeightSet() const
{
    return d->isSet(MinimumHeightKey);
}

tikz::Value Style::minimumWidth() const
{
    return d->value<Value>(MinimumWidthKey, 0.0_cm);
}

bool Style::minimumWidthSet() const
{
    return d->isSet(MinimumWidthKey);
}

void Style::setMinimumHeight(const tikz::Value & height)
{
    setValue(MinimumHeightKey, QVariant::fromValue(height));
}

void Style::setMinimumWidth(const tikz::Value & width)
{
    setValue(MinimumWidthKey, QVariant::fromValue(width));
}

void Style::unsetMinimumHeight()
{
    setValue(MinimumHeightKey, QVariant());
}

void Style::unsetMinimumWidth()
{
    setValue(MinimumWidthKey, QVariant());
}


}
}

// kate: indent-width 4; replace-tabs on;
