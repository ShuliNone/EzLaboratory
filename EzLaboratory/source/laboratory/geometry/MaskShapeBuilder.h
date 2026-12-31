#pragma once

#include <QImage>
#include <QPainterPath>
#include <QSizeF>
#include <QString>

class MaskShapeBuilder
{
public:
    struct Options
    {
        int alphaThreshold = 8;
        qreal simplifyEpsilon = 1.25;
        qreal minimumContourArea = 4.0;
        int insetPixels = 0;
        int maskSmoothPixels = 0;
        int contourSmoothingPasses = 0;
        bool fillHorizontalSpans = true;
        bool keepLargestContour = true;
    };

    static QPainterPath fromImageAlpha(const QString& imagePath, const QSizeF& targetSize);
    static QPainterPath fromImageAlpha(const QString& imagePath,
        const QSizeF& targetSize,
        const Options& options);

    static QPainterPath fromImageAlpha(const QImage& image, const QSizeF& targetSize);
    static QPainterPath fromImageAlpha(const QImage& image,
        const QSizeF& targetSize,
        const Options& options);
};
