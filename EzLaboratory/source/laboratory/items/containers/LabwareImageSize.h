#pragma once

#include <QImageReader>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QtGlobal>

namespace LabwareImageSize
{
    inline QSizeF fromImageHeight(const QString& imagePath,
        qreal targetHeight,
        const QSizeF& fallbackSize)
    {
        const qreal height = qMax<qreal>(0.0, targetHeight);
        if (height <= 0.0) {
            return fallbackSize;
        }

        QImageReader reader(imagePath);
        const QSize imageSize = reader.size();
        if (!imageSize.isValid() || imageSize.width() <= 0 || imageSize.height() <= 0) {
            return fallbackSize;
        }

        return QSizeF(height * (qreal(imageSize.width()) / qreal(imageSize.height())), height);
    }
}
