#ifndef HISTOGRAMDIALOG_H
#define HISTOGRAMDIALOG_H

#include "imageprocessor.h"

#include <QDialog>
#include <QImage>

class QLabel;
class QPushButton;
class HistogramWidget;

class HistogramDialog : public QDialog
{
    Q_OBJECT

public:
    explicit HistogramDialog(const QImage &sourceImage, QWidget *parent = nullptr);

    const HistogramData &histogramData() const { return m_data; }

private:
    void setupUi(const QSize &imageSize);

    HistogramData m_data;
    HistogramWidget *m_chartWidget = nullptr;
    QLabel *m_infoLabel = nullptr;
    QPushButton *m_closeBtn = nullptr;
};

#endif // HISTOGRAMDIALOG_H
