#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QImage>
#include <QRect>

class ImageProcessor
{
public:
    static QImage flipHorizontal(const QImage &src);
    static QImage flipVertical(const QImage &src);
    static QImage crop(const QImage &src, const QRect &rect);
};

#endif // IMAGEPROCESSOR_H