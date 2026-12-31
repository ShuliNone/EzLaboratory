#include "GasItem.h"

#include <QPainter>
#include <QStyleOptionGraphicsItem>

namespace
{
    qreal normalizedRatio(qreal value)
    {
        return qBound<qreal>(0.0, value, 1.0);
    }

    QColor mixedColorFor(const QList<StoredSubstance>& substances,
        const QColor& fallback)
    {
        qreal total = 0.0;
        qreal red = 0.0;
        qreal green = 0.0;
        qreal blue = 0.0;
        qreal alpha = 0.0;

        for (const StoredSubstance& substance : substances) {
            if (!substance.color.isValid() || substance.amountRatio <= 0.0) {
                continue;
            }

            const qreal weight = normalizedRatio(substance.amountRatio);
            total += weight;
            red += substance.color.redF() * weight;
            green += substance.color.greenF() * weight;
            blue += substance.color.blueF() * weight;
            alpha += substance.color.alphaF() * weight;
        }

        if (total <= 0.0) {
            return fallback;
        }

        return QColor::fromRgbF(red / total,
            green / total,
            blue / total,
            alpha / total);
    }
}

GasItem::GasItem(QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , RenderObject()
    , SubstanceObject(MatterState::Gas)
{
    setAcceptedMouseButtons(Qt::NoButton);
    setFlag(QGraphicsItem::ItemIsMovable, false);
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, false);
    setZValue(0.45);
}

GasItem::~GasItem() = default;

QRectF GasItem::boundingRect() const
{
    return renderBoundingRect();
}

void GasItem::paint(QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*)
{
    const qreal density = densityRatio();
    if (!painter || contentBounds().isEmpty() || density <= 0.0) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    applyClip(painter);

    QColor fog = displayColor();
    fog.setAlpha(qRound(18.0 + 54.0 * density));
    painter->setPen(Qt::NoPen);
    painter->setBrush(fog);
    painter->drawPath(gasBodyPath());

    painter->restore();
}

QColor GasItem::color() const
{
    return m_color;
}

void GasItem::setColor(const QColor& color)
{
    if (!color.isValid() || color == m_color) {
        return;
    }

    m_color = color;
    update();
}

void GasItem::onAreaAboutToChange()
{
    prepareGeometryChange();
}

void GasItem::onAreaChanged()
{
    update();
}

void GasItem::onClipEnabledChanged(bool)
{
    update();
}

void GasItem::onSimulationStep(qreal)
{
}

void GasItem::onSubstanceChanged(SubstanceChange)
{
    refreshColorFromSubstances();
    update();
}

qreal GasItem::densityRatio() const
{
    qreal total = 0.0;
    for (const StoredSubstance& substance : substances()) {
        total += normalizedRatio(substance.amountRatio);
    }

    return normalizedRatio(total);
}

QColor GasItem::displayColor() const
{
    if (m_color.isValid()) {
        return m_color;
    }

    return QColor(205, 225, 245, 120);
}

QPainterPath GasItem::gasBodyPath() const
{
    QPainterPath path = RenderObject::clipPath();
    if (path.isEmpty() && !contentBounds().isEmpty()) {
        path.addRect(contentBounds());
    }
    return path;
}

void GasItem::refreshColorFromSubstances()
{
    const QColor next = mixedColorFor(substances(), m_color);
    if (!next.isValid() || next == m_color) {
        return;
    }

    m_color = next;
}
