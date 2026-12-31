#pragma once

#include <QJsonObject>
#include <QList>
#include <QPainterPath>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QStringList>

struct LabwareShapeProfile
{
    QString objectType;
    QString bodyPixmapPath;
    QSizeF objectSize;
    QRectF contentBounds;
    QPainterPath outerCollisionPath;
    QPainterPath contentVolumePath;
};

class LabwareShapeProfileCache
{
public:
    static LabwareShapeProfile profileFor(const QString& objectType);
    static void preload(const QStringList& objectTypes);
    static void preloadCards(const QList<QJsonObject>& cards);
    static bool isCached(const QString& objectType);
    static void clear();
};
