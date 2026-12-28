#ifndef IMAGECANVAS_H
#define IMAGECANVAS_H

#include <QColor>
#include <QGraphicsView>
#include <QImage>
#include <QPointF>
#include <QRect>

class QEvent;
class QGraphicsScene;
class QGraphicsPixmapItem;
class QGraphicsRectItem;

class ImageCanvas : public QGraphicsView
{
    Q_OBJECT

public:
    enum class ToolMode {
        Pan,
        Brush,
        Crop
    };

    explicit ImageCanvas(QWidget *parent = nullptr);

    void setImage(const QImage &image, bool resetView = true);
    QImage image() const { return m_image; }
    bool hasImage() const { return !m_image.isNull(); }

    void setDisplayOrigin(const QPointF &origin);
    QPointF displayOrigin() const { return m_displayOrigin; }

    void setToolMode(ToolMode mode);
    ToolMode toolMode() const { return m_toolMode; }

    void setBrushColor(const QColor &color);
    QColor brushColor() const { return m_brushColor; }

    void setBrushWidth(int width);
    int brushWidth() const { return m_brushWidth; }

    bool hasCropSelection() const;
    QRect cropRect() const;
    void clearCropSelection();

signals:
    void imageModified();
    void cropSelectionChanged(bool hasSelection);
    void cursorInfoChanged(const QString &info);
    void mouseEventMessage(const QString &message);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QPoint mapToImagePixel(const QPointF &viewPos) const;
    void updateCursorInfo(const QPointF &viewPos);
    QPointF clampToImage(const QPointF &scenePos) const;
    void drawStrokeTo(const QPointF &endPoint);
    void refreshPixmap();

    QGraphicsScene *m_scene = nullptr;
    QGraphicsPixmapItem *m_pixmapItem = nullptr;
    QGraphicsRectItem *m_cropRectItem = nullptr;

    QImage m_image;
    QPointF m_displayOrigin = QPointF(30.0, 10.0); // 顯示原點（與滑鼠座標換算共用）
    ToolMode m_toolMode = ToolMode::Pan;

    // 畫筆狀態
    QColor m_brushColor = Qt::red;
    int m_brushWidth = 6;
    bool m_drawing = false;
    QPointF m_lastPoint;

    // 裁切狀態
    bool m_cropping = false;
    QPointF m_cropOrigin;
};

#endif // IMAGECANVAS_H