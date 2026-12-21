#include "imageprocessor.h"

#include <QColor>
#include <QTransform>
#include <cmath>
#include <cstdint>

QImage ImageProcessor::flipHorizontal(const QImage &src)
{
    return mirror(src, true, false);
}

QImage ImageProcessor::flipVertical(const QImage &src)
{
    return mirror(src, false, true);
}

QImage ImageProcessor::mirror(const QImage &src, bool horizontal, bool vertical)
{
    if (src.isNull() || (!horizontal && !vertical))
        return src;
    return src.mirrored(horizontal, vertical);
}

QImage ImageProcessor::rotate(const QImage &src, double angleDegrees)
{
    if (src.isNull() || std::fmod(angleDegrees, 360.0) == 0.0)
        return src;

    QTransform transform;
    transform.rotate(angleDegrees);
    return src.transformed(transform, Qt::SmoothTransformation);
}

QImage ImageProcessor::applyGeometry(const QImage &src, bool flipH, bool flipV, double angleDegrees)
{
    if (src.isNull())
        return QImage();

    QImage result = mirror(src, flipH, flipV);
    result = rotate(result, angleDegrees);
    return result;
}

QImage ImageProcessor::crop(const QImage &src, const QRect &rect)
{
    if (src.isNull())
        return QImage();

    QRect validRect = rect.normalized().intersected(src.rect());
    if (validRect.isEmpty())
        return src;

    return src.copy(validRect);
}

HistogramData ImageProcessor::computeGrayHistogram(const QImage &src)
{
    HistogramData data;
    if (src.isNull() || src.width() <= 0 || src.height() <= 0)
        return data;

    const int width = src.width();
    const int height = src.height();
    std::int64_t graySum = 0;

    if (src.format() == QImage::Format_Grayscale8) {
        for (int y = 0; y < height; ++y) {
            const uchar *row = src.constScanLine(y);
            for (int x = 0; x < width; ++x) {
                const int gray = static_cast<int>(row[x]);
                ++data.bins[gray];
                graySum += gray;
            }
        }
    } else {
        const QImage argb = (src.format() == QImage::Format_ARGB32 || src.format() == QImage::Format_RGB32)
                                ? src
                                : src.convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < height; ++y) {
            const auto *row = reinterpret_cast<const QRgb *>(argb.constScanLine(y));
            for (int x = 0; x < width; ++x) {
                const int gray = qGray(row[x]);
                ++data.bins[gray];
                graySum += gray;
            }
        }
    }

    data.totalPixels = width * height;
    data.meanGray = static_cast<double>(graySum) / static_cast<double>(data.totalPixels);

    bool foundMin = false;
    for (int i = 0; i < 256; ++i) {
        const int count = data.bins[i];
        if (count > 0) {
            if (!foundMin) {
                data.minGray = i;
                foundMin = true;
            }
            data.maxGray = i;
            if (count > data.maxCount) {
                data.maxCount = count;
            }
        }
    }

    if (data.maxCount > 0) {
        for (int i = 0; i < 256; ++i) {
            if (data.bins[i] == data.maxCount) {
                data.peakLevels.append(i);
            }
        }
    }

    return data;
}