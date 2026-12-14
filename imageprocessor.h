#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QImage>
#include <QRect>

class ImageProcessor
{
public:
    static QImage flipHorizontal(const QImage &src);
    static QImage flipVertical(const QImage &src);
    static QImage mirror(const QImage &src, bool horizontal, bool vertical);
    static QImage rotate(const QImage &src, double angleDegrees);
    static QImage applyGeometry(const QImage &src, bool flipH, bool flipV, double angleDegrees);
    static QImage crop(const QImage &src, const QRect &rect);
};

#endif // IMAGEPROCESSOR_H