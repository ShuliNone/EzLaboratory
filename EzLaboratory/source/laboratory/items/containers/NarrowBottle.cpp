#include "NarrowBottle.h"

#include "LabwareImageSize.h"
#include "LabwareShapeProfile.h"
#include "LiquidItem.h"

namespace
{
    constexpr const char* kBottlePath =
        ":/EzLaboratory/images/labcontainer/narrow-neck_bottle/bottle.png";
    constexpr const char* kPlugPath =
        ":/EzLaboratory/images/labcontainer/narrow-neck_bottle/plug.png";
    constexpr const char* kObjectType = "narrow_bottle";
    constexpr qreal kLabwareScale = 1.5;

    constexpr qreal scaled(qreal value)
    {
        return value * kLabwareScale;
    }

    QSizeF scaledSize(qreal width, qreal height)
    {
        return QSizeF(scaled(width), scaled(height));
    }

    QSizeF imageHeightSize(const char* imagePath, qreal width, qreal height)
    {
        return LabwareImageSize::fromImageHeight(QString::fromUtf8(imagePath),
            scaled(height),
            scaledSize(width, height));
    }

    QPointF scaledPoint(qreal x, qreal y)
    {
        return QPointF(scaled(x), scaled(y));
    }

    QRectF scaledRect(qreal x, qreal y, qreal width, qreal height)
    {
        return QRectF(scaled(x), scaled(y), scaled(width), scaled(height));
    }

    LabwareShapeProfile narrowBottleProfile()
    {
        return LabwareShapeProfileCache::profileFor(QString::fromUtf8(kObjectType));
    }
}

NarrowBottle::NarrowBottle(QGraphicsItem* parent)
    : Bottle(QString::fromUtf8(kObjectType),
          QStringLiteral("Narrow Bottle"),
          narrowBottleProfile().bodyPixmapPath,
          QString::fromUtf8(kPlugPath),
          narrowBottleProfile().objectSize,
          imageHeightSize(kPlugPath, 42.0, 56.0),
          parent)
    , LiquidContainer()
    , m_liquidItem(new LiquidItem(this))
{
    setMouthLocalPos(QPointF(objectSize().width() * 0.5, scaled(28.0)));
    setSnapRadius(scaled(36.0));
    setPlugTipLocalPos(QPointF(imageHeightSize(kPlugPath, 42.0, 56.0).width() * 0.5,
        scaled(56.0 * 0.68)));
    const LabwareShapeProfile profile = narrowBottleProfile();
    setShapeProfile(profile.outerCollisionPath, profile.contentVolumePath);
    const QPainterPath mask = inferredContentVolumePath();
    if (!mask.isEmpty()) {
        setInnerBounds(profile.contentBounds);
        setInnerClipPath(mask);
    }
    else {
        setInnerBounds(scaledRect(10.0, 80.0, 76.0, 86.0));
    }
    setLabelGeometry(scaledPoint(25.0, 78.0), scaledSize(46.0, 34.0));
    syncLiquidItem();
}

NarrowBottle::~NarrowBottle() = default;

LiquidItem* NarrowBottle::liquidItem() const
{
    return m_liquidItem;
}

void NarrowBottle::onLiquidChanged()
{
    syncLiquidItem();
}

void NarrowBottle::syncLiquidItem()
{
    if (!m_liquidItem) {
        return;
    }

    qreal fill = 0.0;
    for (const StoredSubstance& liquid : liquids()) {
        fill += liquid.amountRatio;
    }
    fill = qBound<qreal>(0.0, fill, 1.0);

    m_liquidItem->setArea(renderArea(MatterState::Liquid));
    m_liquidItem->setSubstances(liquids());
    m_liquidItem->setFillRatio(fill);
    m_liquidItem->setVisible(fill > 0.0 && hasLiquid());
}
