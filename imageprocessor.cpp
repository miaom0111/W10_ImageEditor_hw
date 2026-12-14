#include "imageprocessor.h"

#include <QTransform>
#include <cmath>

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