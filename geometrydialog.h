#ifndef GEOMETRYDIALOG_H
#define GEOMETRYDIALOG_H

#include <QDialog>
#include <QImage>
#include <QString>

class QCheckBox;
class QDial;
class QLabel;
class QPushButton;
class QResizeEvent;
class QSpinBox;

class GeometryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GeometryDialog(const QImage &sourceImage,
                            const QString &sourceFilePath,
                            QWidget *parent = nullptr);

    QImage resultImage() const { return m_previewImage; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updatePreview();
    void onAngleChanged(int angle);
    void onQuickRotate(int delta);
    void onReset();
    void onSaveResult();

private:
    void setupUi();
    void refreshPreviewPixmap();

    QImage m_sourceImage;   // 唯讀原圖（全程不修改）
    QImage m_previewImage;  // 目前轉換後的預覽結果
    QString m_sourceFilePath;

    // 預覽區與狀態資訊
    QLabel *m_previewLabel = nullptr;
    QLabel *m_infoLabel = nullptr;

    // 鏡射控制項 (R2)
    QCheckBox *m_flipHCheck = nullptr;
    QCheckBox *m_flipVCheck = nullptr;

    // 旋轉控制項 (R3)
    QDial *m_angleDial = nullptr;
    QSpinBox *m_angleSpin = nullptr;

    // 操作按鈕 (R5 / R6)
    QPushButton *m_resetBtn = nullptr;
    QPushButton *m_saveAsBtn = nullptr;
    QPushButton *m_applyBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
};

#endif // GEOMETRYDIALOG_H