#include "WideBottle.h"

#include "LabwareImageSize.h"
#include "LabwareShapeProfile.h"

namespace
{
    constexpr const char* kBottlePath =
        ":/EzLaboratory/images/labcontainer/wide-mouth_bottle/bottle.png";
    constexpr const char* kPlugPath =
        ":/EzLaboratory/images/labcontainer/wide-mouth_bottle/plug.png";
    constexpr const char* kObjectType = "wide_bottle";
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

    LabwareShapeProfile wideBottleProfile()
    {
        return LabwareShapeProfileCache::profileFor(QString::fromUtf8(kObjectType));
    }
}

WideBottle::WideBottle(QGraphicsItem* parent)
    : Bottle(QString::fromUtf8(kObjectType),
          QStringLiteral("Wide Bottle"),
          wideBottleProfile().bodyPixmapPath,
          QString::fromUtf8(kPlugPath),
          wideBottleProfile().objectSize,
          imageHeightSize(kPlugPath, 54.0, 48.0),
          parent)
    , SolidContainer()
    , LiquidContainer()
{
    setMouthLocalPos(QPointF(objectSize().width() * 0.5, scaled(25.0)));
    setSnapRadius(scaled(42.0));
    setPlugTipLocalPos(QPointF(imageHeightSize(kPlugPath, 54.0, 48.0).width() * 0.5,
        scaled(48.0 * 0.72)));
    const LabwareShapeProfile profile = wideBottleProfile();
    setShapeProfile(profile.outerCollisionPath, profile.contentVolumePath);
    const QPainterPath mask = inferredContentVolumePath();
    if (!mask.isEmpty()) {
        setInnerBounds(profile.contentBounds);
        setInnerClipPath(mask);
    }
    else {
        setInnerBounds(scaledRect(10.0, 80.0, 88.0, 86.0));
    }
    setLabelGeometry(scaledPoint(20.0, 76.0), scaledSize(60.0, 38.0));
}

WideBottle::~WideBottle() = default;
