#include "LiquidItem.h"

#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QTimer>
#include <QtMath>

namespace
{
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

            const qreal weight = qBound<qreal>(0.0, substance.amountRatio, 1.0);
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

LiquidItem::LiquidItem(QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , RenderObject()
    , SubstanceObject(MatterState::Liquid)
{
    setAcceptedMouseButtons(Qt::NoButton);
    setFlag(QGraphicsItem::ItemIsMovable, false);
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, false);
    setZValue(0.5);

    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        stepSimulation(0.016);
    });
    m_timer->start();
}

LiquidItem::~LiquidItem() = default;

QRectF LiquidItem::boundingRect() const
{
    return renderBoundingRect();
}

void LiquidItem::paint(QPainter* painter,
    const QStyleOptionGraphicsItem*,
    QWidget*)
{
    if (!painter || contentBounds().isEmpty() || m_fillRatio <= 0.0) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    applyClip(painter);
    painter->setPen(Qt::NoPen);
    painter->setBrush(m_color);
    painter->drawPath(buildLiquidPath());
    painter->restore();
}

qreal LiquidItem::fillRatio() const
{
    return m_fillRatio;
}

void LiquidItem::setFillRatio(qreal ratio)
{
    const qreal next = qBound<qreal>(0.0, ratio, 1.0);
    if (qFuzzyCompare(m_fillRatio + 1.0, next + 1.0)) {
        return;
    }

    m_fillRatio = next;
    update();
}

QColor LiquidItem::color() const
{
    return m_color;
}

void LiquidItem::setColor(const QColor& color)
{
    if (!color.isValid() || m_color == color) {
        return;
    }

    m_color = color;
    update();
}

bool LiquidItem::waveEnabled() const
{
    return m_waveEnabled;
}

void LiquidItem::setWaveEnabled(bool enabled)
{
    m_waveEnabled = enabled;
}

void LiquidItem::onAreaAboutToChange()
{
    prepareGeometryChange();
}

void LiquidItem::onAreaChanged()
{
    update();
}

void LiquidItem::onClipEnabledChanged(bool)
{
    update();
}

void LiquidItem::onSimulationStep(qreal deltaSeconds)
{
    const QGraphicsItem* parent = parentItem();
    if (!parent || !m_waveEnabled || m_fillRatio <= 0.0) {
        update();
        return;
    }

    const qreal parentRotation = parent->rotation();
    const qreal rotationDelta = parentRotation - m_lastParentRotation;
    m_lastParentRotation = parentRotation;

    const QPointF parentScenePos = parent->mapToScene(QPointF(0.0, 0.0));
    QPointF sceneDelta(0.0, 0.0);
    if (m_hasLastParentScenePos) {
        sceneDelta = parentScenePos - m_lastParentScenePos;
    }
    else {
        m_hasLastParentScenePos = true;
    }
    m_lastParentScenePos = parentScenePos;

    const qreal rotationTiltTarget = -parentRotation * 0.18;
    const qreal translationTiltTarget = qBound(-10.0, -sceneDelta.x() * 1.2, 10.0);
    const qreal targetTilt = rotationTiltTarget + translationTiltTarget;
    m_surfaceTilt += (targetTilt - m_surfaceTilt) * qBound<qreal>(0.0, deltaSeconds * 10.0, 1.0);

    m_waveVelocity += rotationDelta * 0.05;
    m_waveVelocity += sceneDelta.x() * 0.003;
    m_waveVelocity *= 0.94;
    m_wavePhase += m_waveVelocity;

    m_waveAmplitude += qAbs(rotationDelta) * 0.20;
    m_waveAmplitude += qAbs(sceneDelta.x()) * 0.11;
    m_waveAmplitude *= 0.93;
    m_waveAmplitude = qBound<qreal>(0.0, m_waveAmplitude, contentBounds().height() * 0.08);

    update();
}

void LiquidItem::onSubstanceChanged(SubstanceChange)
{
    refreshColorFromSubstances();
    update();
}

QPainterPath LiquidItem::effectiveCollisionPath() const
{
    QPainterPath liquid = buildLiquidPath();
    const QPainterPath clip = effectiveClipPath();
    if (!clip.isEmpty()) {
        liquid = liquid.intersected(clip);
    }

    return liquid;
}

QPainterPath LiquidItem::buildLiquidPath() const
{
    QPainterPath path;
    const QRectF rect = contentBounds();
    if (rect.isEmpty() || m_fillRatio <= 0.0) {
        return path;
    }

    const qreal left = rect.left();
    const qreal right = rect.right();
    const qreal bottom = rect.bottom();
    const qreal width = rect.width();
    const qreal height = rect.height();
    const qreal baseY = bottom - height * m_fillRatio;

    path.moveTo(left, bottom);

    const int steps = 24;
    for (int i = 0; i <= steps; ++i) {
        const qreal t = static_cast<qreal>(i) / static_cast<qreal>(steps);
        const qreal x = left + width * t;
        const qreal centered = (t - 0.5) * 2.0;
        const qreal tiltOffset = centered * m_surfaceTilt;
        const qreal waveOffset = qSin(m_wavePhase + t * M_PI * 2.0) * m_waveAmplitude;
        const qreal y = baseY + tiltOffset + waveOffset;
        path.lineTo(x, y);
    }

    path.lineTo(right, bottom);
    path.closeSubpath();
    return path;
}

void LiquidItem::refreshColorFromSubstances()
{
    const QColor next = mixedColorFor(substances(), m_color);
    if (!next.isValid() || next == m_color) {
        return;
    }

    m_color = next;
    update();
}
