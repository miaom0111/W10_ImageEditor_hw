#include "imageprocessor.h"

QImage ImageProcessor::flipHorizontal(const QImage &src)
{
    if (src.isNull())
        return QImage();
    return src.mirrored(true, false);
}

QImage ImageProcessor::flipVertical(const QImage &src)
{
    if (src.isNull())
        return QImage();
    return src.mirrored(false, true);
}

QImage ImageProcessor::crop(const QImage &src, const QRect &rect)
{
    if (src.isNull())
        return QImage();

    // 確保裁切範圍不會超出原圖邊界
    QRect validRect = rect.normalized().intersected(src.rect());
    if (validRect.isEmpty())
        return src;

    return src.copy(validRect);
}