#include "LabwareShapeProfile.h"

#include "LabwareCardJson.h"
#include "LabwareImageSize.h"
#include "MaskShapeBuilder.h"

#include <QHash>
#include <QJsonValue>
#include <QMutex>
#include <QMutexLocker>

namespace
{
    constexpr qreal kLabwareScale = 1.5;
    constexpr const char* kBeakerPath =
        ":/EzLaboratory/images/labcontainer/beaker.png";
    constexpr const char* kNarrowBottlePath =
        ":/EzLaboratory/images/labcontainer/narrow-neck_bottle/bottle.png";
    constexpr const char* kWideBottlePath =
        ":/EzLaboratory/images/labcontainer/wide-mouth_bottle/bottle.png";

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

    QRectF scaledRect(qreal x, qreal y, qreal width, qreal height)
    {
        return QRectF(scaled(x), scaled(y), scaled(width), scaled(height));
    }

    MaskShapeBuilder::Options baseMaskOptions()
    {
        MaskShapeBuilder::Options options;
        options.alphaThreshold = 8;
        options.simplifyEpsilon = 1.25;
        options.maskSmoothPixels = 2;
        options.contourSmoothingPasses = 1;
        options.fillHorizontalSpans = true;
        options.keepLargestContour = true;
        return options;
    }

    MaskShapeBuilder::Options contentOptions(int insetPixels)
    {
        MaskShapeBuilder::Options options = baseMaskOptions();
        options.insetPixels = insetPixels;
        return options;
    }

    QHash<QString, LabwareShapeProfile>& cache()
    {
        static QHash<QString, LabwareShapeProfile> profiles;
        return profiles;
    }

    QMutex& cacheMutex()
    {
        static QMutex mutex;
        return mutex;
    }

    QString normalizedType(const QString& objectType)
    {
        return objectType.trimmed();
    }

    LabwareShapeProfile buildProfile(const QString& objectType)
    {
        LabwareShapeProfile profile;
        profile.objectType = objectType;

        if (objectType == QStringLiteral("beaker")) {
            profile.bodyPixmapPath = QString::fromUtf8(kBeakerPath);
            profile.objectSize = imageHeightSize(kBeakerPath, 150.0, 210.0);
            profile.contentBounds = QRectF(scaled(18.0),
                scaled(36.0),
                profile.objectSize.width() - scaled(36.0),
                profile.objectSize.height() - scaled(52.0));
            profile.outerCollisionPath = MaskShapeBuilder::fromImageAlpha(
                profile.bodyPixmapPath,
                profile.objectSize,
                baseMaskOptions());
            profile.contentVolumePath = MaskShapeBuilder::fromImageAlpha(
                profile.bodyPixmapPath,
                profile.objectSize,
                contentOptions(14));
            return profile;
        }

        if (objectType == QStringLiteral("narrow_bottle")) {
            profile.bodyPixmapPath = QString::fromUtf8(kNarrowBottlePath);
            profile.objectSize = imageHeightSize(kNarrowBottlePath, 96.0, 180.0);
            profile.contentBounds = scaledRect(10.0, 80.0, 76.0, 86.0);
            profile.outerCollisionPath = MaskShapeBuilder::fromImageAlpha(
                profile.bodyPixmapPath,
                profile.objectSize,
                baseMaskOptions());
            profile.contentVolumePath = MaskShapeBuilder::fromImageAlpha(
                profile.bodyPixmapPath,
                profile.objectSize,
                contentOptions(28));
            return profile;
        }

        if (objectType == QStringLiteral("wide_bottle")
            || objectType == QStringLiteral("gas_bottle")) {
            profile.bodyPixmapPath = QString::fromUtf8(kWideBottlePath);
            profile.objectSize = imageHeightSize(kWideBottlePath, 108.0, 180.0);
            profile.contentBounds = objectType == QStringLiteral("gas_bottle")
                ? scaledRect(10.0, 58.0, 88.0, 108.0)
                : scaledRect(10.0, 80.0, 88.0, 86.0);
            profile.outerCollisionPath = MaskShapeBuilder::fromImageAlpha(
                profile.bodyPixmapPath,
                profile.objectSize,
                baseMaskOptions());
            profile.contentVolumePath = MaskShapeBuilder::fromImageAlpha(
                profile.bodyPixmapPath,
                profile.objectSize,
                contentOptions(28));
            return profile;
        }

        return profile;
    }
}

LabwareShapeProfile LabwareShapeProfileCache::profileFor(const QString& objectType)
{
    const QString type = normalizedType(objectType);
    {
        QMutexLocker locker(&cacheMutex());
        const QHash<QString, LabwareShapeProfile>& profiles = cache();
        if (profiles.contains(type)) {
            return profiles.value(type);
        }
    }

    const LabwareShapeProfile builtProfile = buildProfile(type);

    QMutexLocker locker(&cacheMutex());
    QHash<QString, LabwareShapeProfile>& profiles = cache();
    if (!profiles.contains(type)) {
        profiles.insert(type, builtProfile);
    }
    return profiles.value(type);
}

void LabwareShapeProfileCache::preload(const QStringList& objectTypes)
{
    for (const QString& objectType : objectTypes) {
        const QString type = normalizedType(objectType);
        if (!type.isEmpty()) {
            profileFor(type);
        }
    }
}

void LabwareShapeProfileCache::preloadCards(const QList<QJsonObject>& cards)
{
    QStringList objectTypes;
    objectTypes.reserve(cards.size());

    for (const QJsonObject& card : cards) {
        const QString objectType = card.value(QString::fromLatin1(LabwareCardJson::ObjectType))
            .toString();
        const QString type = card.value(QString::fromLatin1(LabwareCardJson::ShapeProfileId))
            .toString(objectType)
            .trimmed();
        if (!type.isEmpty() && !objectTypes.contains(type)) {
            objectTypes.push_back(type);
        }
    }

    preload(objectTypes);
}

bool LabwareShapeProfileCache::isCached(const QString& objectType)
{
    QMutexLocker locker(&cacheMutex());
    return cache().contains(normalizedType(objectType));
}

void LabwareShapeProfileCache::clear()
{
    QMutexLocker locker(&cacheMutex());
    cache().clear();
}
