#include "imagecanvas.h"

#include <QDebug>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QWheelEvent>
#include <QtMath>
#include <algorithm>

ImageCanvas::ImageCanvas(QWidget *parent)
    : QGraphicsView(parent)
{
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);

    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);
    setBackgroundBrush(QBrush(QColor(45, 45, 48)));
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setMouseTracking(true);
    viewport()->setMouseTracking(true);

    m_pixmapItem = m_scene->addPixmap(QPixmap());
    m_pixmapItem->setPos(m_displayOrigin);

    // 預先建立裁切框物件，預設隱藏，避免重複 clear() 產生懸空指標
    m_cropRectItem = m_scene->addRect(QRectF());
    QPen cropPen(QColor(0, 200, 255), 2, Qt::DashLine);
    cropPen.setCosmetic(true); // 無論畫布縮放倍率，框線維持固定寬度
    m_cropRectItem->setPen(cropPen);
    m_cropRectItem->setBrush(QColor(0, 160, 255, 45));
    m_cropRectItem->setZValue(10);
    m_cropRectItem->setVisible(false);
}

void ImageCanvas::setImage(const QImage &image, bool resetView)
{
    // 統一轉為 ARGB32，確保所有格式（如索引色 PNG）都能直接用 QPainter 繪圖
    m_image = image.isNull() ? QImage() : image.convertToFormat(QImage::Format_ARGB32);
    clearCropSelection();
    refreshPixmap();

    if (!m_image.isNull()) {
        m_pixmapItem->setPos(m_displayOrigin);
        m_scene->setSceneRect(QRectF(m_displayOrigin, m_image.size()));
        if (resetView) {
            resetTransform();
            fitInView(m_pixmapItem, Qt::KeepAspectRatio);
        }
    } else {
        m_scene->setSceneRect(QRectF());
    }
    emit cursorInfoChanged(QString());
}

void ImageCanvas::setDisplayOrigin(const QPointF &origin)
{
    m_displayOrigin = origin;
    m_pixmapItem->setPos(m_displayOrigin);
    if (!m_image.isNull()) {
        m_scene->setSceneRect(QRectF(m_displayOrigin, m_image.size()));
    }
    clearCropSelection();
    emit cursorInfoChanged(QString());
}

void ImageCanvas::setToolMode(ToolMode mode)
{
    m_toolMode = mode;
    m_drawing = false;
    m_cropping = false;

    if (mode != ToolMode::Crop) {
        clearCropSelection();
    }

    if (mode == ToolMode::Pan) {
        setDragMode(QGraphicsView::ScrollHandDrag);
        viewport()->unsetCursor();
    } else {
        setDragMode(QGraphicsView::NoDrag);
        viewport()->setCursor(Qt::CrossCursor);
    }
}

void ImageCanvas::setBrushColor(const QColor &color)
{
    if (color.isValid())
        m_brushColor = color;
}

void ImageCanvas::setBrushWidth(int width)
{
    m_brushWidth = std::clamp(width, 1, 100);
}

bool ImageCanvas::hasCropSelection() const
{
    if (!m_cropRectItem->isVisible())
        return false;
    QRect r = cropRect();
    return r.width() >= 2 && r.height() >= 2;
}

QRect ImageCanvas::cropRect() const
{
    if (!m_cropRectItem->isVisible() || m_image.isNull())
        return QRect();
    return m_cropRectItem->rect()
        .translated(-m_displayOrigin)
        .toAlignedRect()
        .intersected(m_image.rect());
}

void ImageCanvas::clearCropSelection()
{
    m_cropping = false;
    m_cropRectItem->setVisible(false);
    m_cropRectItem->setRect(QRectF());
    emit cropSelectionChanged(false);
}

void ImageCanvas::wheelEvent(QWheelEvent *event)
{
    if (!hasImage()) {
        QGraphicsView::wheelEvent(event);
        return;
    }

    constexpr double zoomFactor = 1.15;
    if (event->angleDelta().y() > 0) {
        scale(zoomFactor, zoomFactor);
    } else if (event->angleDelta().y() < 0) {
        scale(1.0 / zoomFactor, 1.0 / zoomFactor);
    }
    event->accept();
}

void ImageCanvas::mousePressEvent(QMouseEvent *event)
{
    const bool leftDown = (event->buttons() & Qt::LeftButton) != 0;
    const QPoint viewPos = event->position().toPoint();
    if (hasImage()) {
        const QPoint p = mapToImagePixel(event->position());
        const QString coordText = QString("(%1, %2)").arg(p.x()).arg(p.y());
        qDebug().noquote() << QStringLiteral("[Mouse] press view=(%1, %2) img=%3 left=%4")
                                  .arg(viewPos.x())
                                  .arg(viewPos.y())
                                  .arg(coordText, leftDown ? QStringLiteral("按住") : QStringLiteral("放開"));
        if (event->button() == Qt::LeftButton) {
            emit mouseEventMessage(QStringLiteral("左鍵:") + coordText);
        } else if (event->button() == Qt::RightButton) {
            emit mouseEventMessage(QStringLiteral("右鍵:") + coordText);
        } else if (event->button() == Qt::MiddleButton) {
            emit mouseEventMessage(QStringLiteral("中鍵:") + coordText);
        }
    } else {
        qDebug().noquote() << QStringLiteral("[Mouse] press view=(%1, %2) img=無 left=%3")
                                  .arg(viewPos.x())
                                  .arg(viewPos.y())
                                  .arg(leftDown ? QStringLiteral("按住") : QStringLiteral("放開"));
    }

    if (!hasImage() || event->button() != Qt::LeftButton || m_toolMode == ToolMode::Pan) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    QPointF scenePos = mapToScene(event->pos());

    if (m_toolMode == ToolMode::Brush) {
        m_drawing = true;
        m_lastPoint = scenePos;
        drawStrokeTo(scenePos); // 單擊也能畫出圓點
        emit imageModified();
        event->accept();
    } else if (m_toolMode == ToolMode::Crop) {
        m_cropping = true;
        m_cropOrigin = clampToImage(scenePos);
        m_cropRectItem->setRect(QRectF(m_cropOrigin, m_cropOrigin));
        m_cropRectItem->setVisible(true);
        emit cropSelectionChanged(false);
        event->accept();
    }
}

void ImageCanvas::mouseMoveEvent(QMouseEvent *event)
{
    updateCursorInfo(event->position());

    if (event->buttons() & Qt::LeftButton) {
        const QPoint viewPos = event->position().toPoint();
        const QString imgText = hasImage()
                                    ? QString("(%1, %2)")
                                          .arg(mapToImagePixel(event->position()).x())
                                          .arg(mapToImagePixel(event->position()).y())
                                    : QStringLiteral("無");
        qDebug().noquote() << QStringLiteral("[Mouse] move view=(%1, %2) img=%3 left=按住")
                                  .arg(viewPos.x())
                                  .arg(viewPos.y())
                                  .arg(imgText);
    }

    if (m_toolMode == ToolMode::Brush && m_drawing) {
        QPointF scenePos = mapToScene(event->pos());
        drawStrokeTo(scenePos);
        event->accept();
    } else if (m_toolMode == ToolMode::Crop && m_cropping) {
        QPointF currentPos = clampToImage(mapToScene(event->pos()));
        QRectF rect = QRectF(m_cropOrigin, currentPos).normalized();
        m_cropRectItem->setRect(rect);
        event->accept();
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }
}

void ImageCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    const bool leftDown = (event->buttons() & Qt::LeftButton) != 0;
    const QPoint viewPos = event->position().toPoint();
    if (hasImage()) {
        const QPoint p = mapToImagePixel(event->position());
        const QString coordText = QString("(%1, %2)").arg(p.x()).arg(p.y());
        qDebug().noquote() << QStringLiteral("[Mouse] release view=(%1, %2) img=%3 left=%4")
                                  .arg(viewPos.x())
                                  .arg(viewPos.y())
                                  .arg(coordText, leftDown ? QStringLiteral("按住") : QStringLiteral("放開"));
        emit mouseEventMessage(QStringLiteral("釋放:") + coordText);
    } else {
        qDebug().noquote() << QStringLiteral("[Mouse] release view=(%1, %2) img=無 left=%3")
                                  .arg(viewPos.x())
                                  .arg(viewPos.y())
                                  .arg(leftDown ? QStringLiteral("按住") : QStringLiteral("放開"));
    }

    if (event->button() == Qt::LeftButton && m_toolMode == ToolMode::Brush && m_drawing) {
        m_drawing = false;
        emit imageModified();
        event->accept();
    } else if (event->button() == Qt::LeftButton && m_toolMode == ToolMode::Crop && m_cropping) {
        m_cropping = false;
        if (hasCropSelection()) {
            emit cropSelectionChanged(true);
        } else {
            clearCropSelection();
        }
        event->accept();
    } else {
        QGraphicsView::mouseReleaseEvent(event);
    }
}

void ImageCanvas::leaveEvent(QEvent *event)
{
    emit cursorInfoChanged(QStringLiteral("影像外"));
    QGraphicsView::leaveEvent(event);
}

QPoint ImageCanvas::mapToImagePixel(const QPointF &viewPos) const
{
    const QPointF scenePos = mapToScene(viewPos.toPoint());
    const int imgX = qFloor(scenePos.x() - m_displayOrigin.x());
    const int imgY = qFloor(scenePos.y() - m_displayOrigin.y());
    return QPoint(imgX, imgY);
}

void ImageCanvas::updateCursorInfo(const QPointF &viewPos)
{
    if (!hasImage()) {
        emit cursorInfoChanged(QString());
        return;
    }

    const QPoint p = mapToImagePixel(viewPos);
    const QString coordText = QString("(%1, %2)").arg(p.x()).arg(p.y());
    if (m_image.valid(p)) {
        const QColor c = m_image.pixelColor(p);
        if (c.red() == c.green() && c.green() == c.blue()) {
            emit cursorInfoChanged(QString("%1 = %2").arg(coordText).arg(c.red()));
        } else {
            emit cursorInfoChanged(
                QString("%1 = RGB(%2, %3, %4)").arg(coordText).arg(c.red()).arg(c.green()).arg(c.blue()));
        }
    } else {
        emit cursorInfoChanged(QStringLiteral("%1 影像外").arg(coordText));
    }
}

QPointF ImageCanvas::clampToImage(const QPointF &scenePos) const
{
    if (m_image.isNull())
        return scenePos;

    double x = std::clamp(scenePos.x(),
                          m_displayOrigin.x(),
                          m_displayOrigin.x() + static_cast<double>(m_image.width()));
    double y = std::clamp(scenePos.y(),
                          m_displayOrigin.y(),
                          m_displayOrigin.y() + static_cast<double>(m_image.height()));
    return QPointF(x, y);
}

void ImageCanvas::drawStrokeTo(const QPointF &endPoint)
{
    QPainter painter(&m_image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(m_brushColor, m_brushWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.drawLine(m_lastPoint - m_displayOrigin, endPoint - m_displayOrigin);
    painter.end();

    m_lastPoint = endPoint;
    refreshPixmap();
}

void ImageCanvas::refreshPixmap()
{
    m_pixmapItem->setPixmap(m_image.isNull() ? QPixmap() : QPixmap::fromImage(m_image));
}