#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QImage>
#include <QList>
#include <QRect>
#include <array>

struct HistogramData
{
    std::array<int, 256> bins{};
    int totalPixels = 0;
    int maxCount = 0;
    int minGray = 0;
    int maxGray = 0;
    double meanGray = 0.0;
    QList<int> peakLevels;
};

class ImageProcessor
{
public:
    static QImage flipHorizontal(const QImage &src);
    static QImage flipVertical(const QImage &src);
    static QImage mirror(const QImage &src, bool horizontal, bool vertical);
    static QImage rotate(const QImage &src, double angleDegrees);
    static QImage applyGeometry(const QImage &src, bool flipH, bool flipV, double angleDegrees);
    static QImage crop(const QImage &src, const QRect &rect);
    static HistogramData computeGrayHistogram(const QImage &src);
};

#endif // IMAGEPROCESSOR_H