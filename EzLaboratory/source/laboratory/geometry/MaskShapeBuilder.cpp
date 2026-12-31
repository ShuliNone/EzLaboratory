#include "MaskShapeBuilder.h"

#include <opencv2/imgproc.hpp>

#include <QColor>
#include <QPointF>
#include <QtGlobal>

#include <algorithm>
#include <numeric>
#include <vector>

namespace
{
    QSizeF normalizedTargetSize(const QImage& image, const QSizeF& targetSize)
    {
        if (targetSize.isValid() && targetSize.width() > 0.0 && targetSize.height() > 0.0) {
            return targetSize;
        }

        return QSizeF(image.width(), image.height());
    }

    cv::Mat alphaMaskForImage(const QImage& image, const MaskShapeBuilder::Options& options)
    {
        const int threshold = qBound(0, options.alphaThreshold, 255);
        cv::Mat mask(image.height(), image.width(), CV_8UC1, cv::Scalar(0));

        for (int y = 0; y < image.height(); ++y) {
            uchar* row = mask.ptr<uchar>(y);
            for (int x = 0; x < image.width(); ++x) {
                row[x] = qAlpha(image.pixel(x, y)) > threshold ? 255 : 0;
            }
        }

        return mask;
    }

    void fillHorizontalSpans(cv::Mat& mask)
    {
        for (int y = 0; y < mask.rows; ++y) {
            uchar* row = mask.ptr<uchar>(y);
            int left = -1;
            int right = -1;

            for (int x = 0; x < mask.cols; ++x) {
                if (row[x] == 0) {
                    continue;
                }

                if (left < 0) {
                    left = x;
                }
                right = x;
            }

            if (left < 0) {
                continue;
            }

            for (int x = left; x <= right; ++x) {
                row[x] = 255;
            }
        }
    }

    void smoothMask(cv::Mat& mask, int smoothPixels)
    {
        const int smooth = qMax(0, smoothPixels);
        if (smooth <= 0 || mask.empty()) {
            return;
        }

        const int kernelSize = smooth * 2 + 1;
        const cv::Mat kernel = cv::getStructuringElement(
            cv::MORPH_ELLIPSE,
            cv::Size(kernelSize, kernelSize));

        cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);
    }

    void shrinkMask(cv::Mat& mask, int insetPixels)
    {
        const int inset = qMax(0, insetPixels);
        if (inset <= 0 || mask.empty()) {
            return;
        }

        const int kernelSize = inset * 2 + 1;
        const cv::Mat kernel = cv::getStructuringElement(
            cv::MORPH_ELLIPSE,
            cv::Size(kernelSize, kernelSize));
        cv::erode(mask, mask, kernel);
    }

    QPointF scaledPoint(const cv::Point& point,
        const QSize& sourceSize,
        const QSizeF& targetSize)
    {
        const qreal sx = targetSize.width() / qMax(1, sourceSize.width() - 1);
        const qreal sy = targetSize.height() / qMax(1, sourceSize.height() - 1);
        return QPointF(point.x * sx, point.y * sy);
    }

    QPointF mixPoint(const QPointF& a, const QPointF& b, qreal t)
    {
        return QPointF(a.x() + (b.x() - a.x()) * t, a.y() + (b.y() - a.y()) * t);
    }

    QVector<QPointF> smoothedClosedPoints(QVector<QPointF> points, int passes)
    {
        const int smoothingPasses = qBound(0, passes, 4);
        if (points.size() < 3 || smoothingPasses <= 0) {
            return points;
        }

        for (int pass = 0; pass < smoothingPasses; ++pass) {
            QVector<QPointF> next;
            next.reserve(points.size() * 2);
            for (int i = 0; i < points.size(); ++i) {
                const QPointF current = points[i];
                const QPointF following = points[(i + 1) % points.size()];
                next.append(mixPoint(current, following, 0.25));
                next.append(mixPoint(current, following, 0.75));
            }
            points = next;
        }

        return points;
    }

    QPainterPath pathForContour(const std::vector<cv::Point>& contour,
        const QSize& sourceSize,
        const QSizeF& targetSize,
        qreal simplifyEpsilon,
        int contourSmoothingPasses)
    {
        std::vector<cv::Point> simplified;
        if (simplifyEpsilon > 0.0) {
            cv::approxPolyDP(contour, simplified, simplifyEpsilon, true);
        }
        else {
            simplified = contour;
        }

        QPainterPath path;
        if (simplified.size() < 3) {
            return path;
        }

        QVector<QPointF> points;
        points.reserve(static_cast<int>(simplified.size()));
        for (const cv::Point& point : simplified) {
            points.append(scaledPoint(point, sourceSize, targetSize));
        }
        points = smoothedClosedPoints(points, contourSmoothingPasses);
        if (points.size() < 3) {
            return path;
        }

        path.moveTo(points.first());
        for (int i = 1; i < points.size(); ++i) {
            path.lineTo(points[i]);
        }
        path.closeSubpath();
        return path;
    }
}

QPainterPath MaskShapeBuilder::fromImageAlpha(const QString& imagePath,
    const QSizeF& targetSize)
{
    return fromImageAlpha(imagePath, targetSize, Options());
}

QPainterPath MaskShapeBuilder::fromImageAlpha(const QString& imagePath,
    const QSizeF& targetSize,
    const Options& options)
{
    const QImage image(imagePath);
    return fromImageAlpha(image, targetSize, options);
}

QPainterPath MaskShapeBuilder::fromImageAlpha(const QImage& image, const QSizeF& targetSize)
{
    return fromImageAlpha(image, targetSize, Options());
}

QPainterPath MaskShapeBuilder::fromImageAlpha(const QImage& image,
    const QSizeF& targetSize,
    const Options& options)
{
    QPainterPath result;
    result.setFillRule(Qt::WindingFill);

    if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
        return result;
    }

    cv::Mat mask = alphaMaskForImage(image.convertToFormat(QImage::Format_ARGB32), options);
    if (options.fillHorizontalSpans) {
        fillHorizontalSpans(mask);
    }
    smoothMask(mask, options.maskSmoothPixels);
    shrinkMask(mask, options.insetPixels);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        return result;
    }

    std::vector<int> contourOrder(contours.size());
    std::iota(contourOrder.begin(), contourOrder.end(), 0);
    std::sort(contourOrder.begin(), contourOrder.end(), [&contours](int left, int right) {
        return cv::contourArea(contours[left]) > cv::contourArea(contours[right]);
    });

    const QSizeF normalizedSize = normalizedTargetSize(image, targetSize);
    const QSize sourceSize(image.width(), image.height());
    const qreal minimumArea = qMax<qreal>(0.0, options.minimumContourArea);
    const qreal simplifyEpsilon = qMax<qreal>(0.0, options.simplifyEpsilon);
    const int contourSmoothingPasses = qBound(0, options.contourSmoothingPasses, 4);

    for (int contourIndex : contourOrder) {
        const std::vector<cv::Point>& contour = contours[contourIndex];
        if (cv::contourArea(contour) < minimumArea) {
            continue;
        }

        result.addPath(pathForContour(contour,
            sourceSize,
            normalizedSize,
            simplifyEpsilon,
            contourSmoothingPasses));
        if (options.keepLargestContour) {
            break;
        }
    }

    return result.simplified();
}
