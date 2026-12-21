#include "histogramdialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QStringList>
#include <QToolTip>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>

class HistogramWidget : public QWidget
{
public:
    explicit HistogramWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(540, 260);
        setMouseTracking(true);
    }

    void setHistogramData(const HistogramData &data)
    {
        m_data = data;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);

        // 背景
        painter.fillRect(rect(), QColor(45, 45, 48));

        const QRectF plotRect = computePlotRect();
        if (plotRect.width() <= 0 || plotRect.height() <= 0)
            return;

        // 繪圖區底色與外框
        painter.fillRect(plotRect, QColor(30, 30, 34));

        // 水平參考格線與 Y 軸刻度
        constexpr int yTicks = 4;
        QPen gridPen(QColor(70, 70, 76), 1, Qt::DashLine);
        QPen labelPen(QColor(210, 210, 215));
        QFont tickFont = font();
        tickFont.setPointSize(8);
        painter.setFont(tickFont);

        for (int i = 0; i <= yTicks; ++i) {
            const double frac = static_cast<double>(i) / yTicks;
            const double y = plotRect.bottom() - frac * plotRect.height();

            if (i > 0 && i < yTicks) {
                painter.setPen(gridPen);
                painter.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));
            }

            const int tickVal = (m_data.maxCount > 0)
                                    ? static_cast<int>(std::llround(frac * m_data.maxCount))
                                    : 0;
            painter.setPen(labelPen);
            painter.drawText(QRectF(4, y - 8, plotRect.left() - 10, 16),
                             Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(tickVal));
        }

        // 繪製 256 根直方圖柱狀
        if (m_data.maxCount > 0) {
            const double barWidth = plotRect.width() / 256.0;
            const QColor normalColor(100, 181, 246);
            const QColor peakColor(255, 183, 77);

            for (int i = 0; i < 256; ++i) {
                const int count = m_data.bins[i];
                if (count <= 0)
                    continue;

                const double ratio = static_cast<double>(count) / static_cast<double>(m_data.maxCount);
                // 對非零灰階保底 1 px 高度，避免極端單峰讓其他灰階完全不可見
                const double barHeight = std::max(1.0, ratio * plotRect.height());
                const double x = plotRect.left() + i * barWidth;
                const double w = std::max(1.0, barWidth);
                const QRectF barRect(x, plotRect.bottom() - barHeight, w, barHeight);

                const QColor &color = (count == m_data.maxCount) ? peakColor : normalColor;
                painter.fillRect(barRect, color);
            }
        } else {
            painter.setPen(labelPen);
            painter.drawText(plotRect, Qt::AlignCenter, "無可統計的像素資料");
        }

        // 座標軸外框
        painter.setPen(QPen(QColor(150, 150, 158), 1));
        painter.drawRect(plotRect);

        // X 軸刻度（0, 64, 128, 192, 255）
        constexpr int xTicks[] = {0, 64, 128, 192, 255};
        painter.setPen(labelPen);
        for (int level : xTicks) {
            const double x = plotRect.left() + (level / 255.0) * plotRect.width();
            painter.drawLine(QPointF(x, plotRect.bottom()), QPointF(x, plotRect.bottom() + 4));
            painter.drawText(QRectF(x - 18, plotRect.bottom() + 6, 36, 16),
                             Qt::AlignHCenter | Qt::AlignTop,
                             QString::number(level));
        }

        // 軸標題
        painter.drawText(QRectF(plotRect.left(), plotRect.bottom() + 22, plotRect.width(), 16),
                         Qt::AlignHCenter | Qt::AlignTop,
                         "灰階值 (0 - 255)");
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const QRectF plotRect = computePlotRect();
        const QPointF pos = event->position();

        if (plotRect.contains(pos) && m_data.totalPixels > 0) {
            const double norm = (pos.x() - plotRect.left()) / plotRect.width();
            const int level = std::clamp(static_cast<int>(norm * 256.0), 0, 255);
            const int count = m_data.bins[level];
            const double pct = 100.0 * static_cast<double>(count) / static_cast<double>(m_data.totalPixels);
            QToolTip::showText(
                event->globalPosition().toPoint(),
                QString("灰階 %1：%2 次 (%3%)").arg(level).arg(count).arg(pct, 0, 'f', 2),
                this);
        } else {
            QToolTip::hideText();
        }

        QWidget::mouseMoveEvent(event);
    }

private:
    QRectF computePlotRect() const
    {
        constexpr double leftMargin = 64.0;
        constexpr double rightMargin = 20.0;
        constexpr double topMargin = 16.0;
        constexpr double bottomMargin = 44.0;
        return QRectF(leftMargin,
                      topMargin,
                      width() - leftMargin - rightMargin,
                      height() - topMargin - bottomMargin);
    }

    HistogramData m_data;
};

HistogramDialog::HistogramDialog(const QImage &sourceImage, QWidget *parent)
    : QDialog(parent)
    , m_data(ImageProcessor::computeGrayHistogram(sourceImage))
{
    setWindowTitle("灰階直方圖");
    resize(700, 440);
    setupUi(sourceImage.size());
}

void HistogramDialog::setupUi(const QSize &imageSize)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setSpacing(12);

    m_chartWidget = new HistogramWidget(this);
    m_chartWidget->setHistogramData(m_data);
    rootLayout->addWidget(m_chartWidget, 1);

    // 整理最高柱文字（支援並列最高）
    QString peakText = "無";
    if (m_data.maxCount > 0 && !m_data.peakLevels.isEmpty()) {
        QStringList levels;
        for (int level : m_data.peakLevels) {
            levels.append(QString::number(level));
        }
        peakText = QString("灰階 %1（次數：%2）").arg(levels.join("、")).arg(m_data.maxCount);
    }

    m_infoLabel = new QLabel(this);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setStyleSheet(
        "QLabel { background-color: #F3F4F6; color: #222222; border: 1px solid #D1D5DB; "
        "border-radius: 4px; padding: 8px 10px; }");
    m_infoLabel->setText(
        QString("影像尺寸：%1 × %2　|　總像素數：%3\n"
                "最高柱：%4\n"
                "灰階範圍：%5 ~ %6　|　平均灰階：%7")
            .arg(imageSize.width())
            .arg(imageSize.height())
            .arg(m_data.totalPixels)
            .arg(peakText)
            .arg(m_data.minGray)
            .arg(m_data.maxGray)
            .arg(m_data.meanGray, 0, 'f', 2));
    rootLayout->addWidget(m_infoLabel);

    auto *buttonRow = new QHBoxLayout();
    buttonRow->addStretch();
    m_closeBtn = new QPushButton("關閉", this);
    m_closeBtn->setDefault(true);
    m_closeBtn->setMinimumWidth(96);
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    buttonRow->addWidget(m_closeBtn);
    rootLayout->addLayout(buttonRow);
}
