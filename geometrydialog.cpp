#include "geometrydialog.h"
#include "imageprocessor.h"

#include <QCheckBox>
#include <QDial>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

GeometryDialog::GeometryDialog(const QImage &sourceImage,
                               const QString &sourceFilePath,
                               QWidget *parent)
    : QDialog(parent)
    , m_sourceImage(sourceImage)
    , m_previewImage(sourceImage)
    , m_sourceFilePath(sourceFilePath)
{
    setWindowTitle("幾何轉換 — 鏡射與旋轉");
    resize(920, 620);

    setupUi();
    updatePreview();
}

void GeometryDialog::setupUi()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setSpacing(14);

    // --- 左側：即時預覽區 (R1) ---
    m_previewLabel = new QLabel(this);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumSize(460, 380);
    m_previewLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_previewLabel->setStyleSheet(
        "QLabel { background-color: #2D2D30; border: 1px solid #555555; border-radius: 4px; }");
    rootLayout->addWidget(m_previewLabel, 1);

    // --- 右側：控制面板 ---
    auto *controlLayout = new QVBoxLayout();
    controlLayout->setSpacing(12);

    // 1. 鏡射群組 (R2：水平 / 垂直 / 雙向)
    auto *mirrorGroup = new QGroupBox("鏡射翻轉 (Mirror)", this);
    auto *mirrorLayout = new QVBoxLayout(mirrorGroup);
    m_flipHCheck = new QCheckBox("水平鏡射（左右顛倒）", this);
    m_flipVCheck = new QCheckBox("垂直鏡射（上下顛倒）", this);
    mirrorLayout->addWidget(m_flipHCheck);
    mirrorLayout->addWidget(m_flipVCheck);
    controlLayout->addWidget(mirrorGroup);

    connect(m_flipHCheck, &QCheckBox::toggled, this, &GeometryDialog::updatePreview);
    connect(m_flipVCheck, &QCheckBox::toggled, this, &GeometryDialog::updatePreview);

    // 2. 旋轉群組 (R3：旋鈕 + 數值輸入 + 快速旋轉)
    auto *rotateGroup = new QGroupBox("旋轉角度 (Rotate)", this);
    auto *rotateLayout = new QVBoxLayout(rotateGroup);

    m_angleDial = new QDial(this);
    m_angleDial->setRange(0, 359);
    m_angleDial->setWrapping(true);
    m_angleDial->setNotchesVisible(true);
    m_angleDial->setFixedSize(130, 130);
    rotateLayout->addWidget(m_angleDial, 0, Qt::AlignHCenter);

    auto *spinRow = new QHBoxLayout();
    spinRow->addWidget(new QLabel("角度：", this));
    m_angleSpin = new QSpinBox(this);
    m_angleSpin->setRange(0, 359);
    m_angleSpin->setWrapping(true);
    m_angleSpin->setSuffix("°");
    spinRow->addWidget(m_angleSpin, 1);
    rotateLayout->addLayout(spinRow);

    auto *quickRow = new QHBoxLayout();
    auto *rotLeftBtn = new QPushButton("-90°", this);
    auto *rotRightBtn = new QPushButton("+90°", this);
    quickRow->addWidget(rotLeftBtn);
    quickRow->addWidget(rotRightBtn);
    rotateLayout->addLayout(quickRow);

    controlLayout->addWidget(rotateGroup);

    connect(m_angleDial, &QDial::valueChanged, this, &GeometryDialog::onAngleChanged);
    connect(m_angleSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &GeometryDialog::onAngleChanged);
    connect(rotLeftBtn, &QPushButton::clicked, this, [this]() { onQuickRotate(-90); });
    connect(rotRightBtn, &QPushButton::clicked, this, [this]() { onQuickRotate(90); });

    // 3. 轉換狀態資訊（方便辨識目前結果）
    m_infoLabel = new QLabel(this);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setStyleSheet(
        "QLabel { background-color: #F3F4F6; color: #222222; border: 1px solid #D1D5DB; "
        "border-radius: 4px; padding: 8px; }");
    controlLayout->addWidget(m_infoLabel);

    controlLayout->addStretch();

    // 4. 動作按鈕區 (R5 / R6)
    m_resetBtn = new QPushButton("重設為原圖", this);
    m_saveAsBtn = new QPushButton("另存結果...", this);
    m_saveAsBtn->setStyleSheet(
        "QPushButton { background-color: #1A73E8; color: white; font-weight: bold; padding: 6px; }");
    m_applyBtn = new QPushButton("套用至主視窗", this);
    m_closeBtn = new QPushButton("關閉", this);

    controlLayout->addWidget(m_resetBtn);
    controlLayout->addWidget(m_saveAsBtn);
    controlLayout->addWidget(m_applyBtn);
    controlLayout->addWidget(m_closeBtn);

    connect(m_resetBtn, &QPushButton::clicked, this, &GeometryDialog::onReset);
    connect(m_saveAsBtn, &QPushButton::clicked, this, &GeometryDialog::onSaveResult);
    connect(m_applyBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    auto *controlContainer = new QWidget(this);
    controlContainer->setLayout(controlLayout);
    controlContainer->setFixedWidth(250);
    rootLayout->addWidget(controlContainer);
}

void GeometryDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    refreshPreviewPixmap();
}

void GeometryDialog::onAngleChanged(int angle)
{
    const QSignalBlocker blockDial(m_angleDial);
    const QSignalBlocker blockSpin(m_angleSpin);
    m_angleDial->setValue(angle);
    m_angleSpin->setValue(angle);
    updatePreview();
}

void GeometryDialog::onQuickRotate(int delta)
{
    int nextAngle = (m_angleSpin->value() + delta) % 360;
    if (nextAngle < 0)
        nextAngle += 360;
    onAngleChanged(nextAngle);
}

void GeometryDialog::onReset()
{
    const QSignalBlocker blockH(m_flipHCheck);
    const QSignalBlocker blockV(m_flipVCheck);
    const QSignalBlocker blockDial(m_angleDial);
    const QSignalBlocker blockSpin(m_angleSpin);

    m_flipHCheck->setChecked(false);
    m_flipVCheck->setChecked(false);
    m_angleDial->setValue(0);
    m_angleSpin->setValue(0);
    updatePreview();
}

void GeometryDialog::updatePreview()
{
    if (m_sourceImage.isNull())
        return;

    bool flipH = m_flipHCheck->isChecked();
    bool flipV = m_flipVCheck->isChecked();
    int angle = m_angleSpin->value();

    // 每次皆從唯讀原圖重算，避免多次旋轉造成畫質模糊
    m_previewImage = ImageProcessor::applyGeometry(m_sourceImage, flipH, flipV, angle);
    refreshPreviewPixmap();

    QString mirrorText = "無";
    if (flipH && flipV)
        mirrorText = "水平＋垂直（雙向）";
    else if (flipH)
        mirrorText = "水平鏡射";
    else if (flipV)
        mirrorText = "垂直鏡射";

    m_infoLabel->setText(
        QString("鏡射：%1\n旋轉：%2°\n輸出尺寸：%3 x %4")
            .arg(mirrorText)
            .arg(angle)
            .arg(m_previewImage.width())
            .arg(m_previewImage.height()));
}

void GeometryDialog::refreshPreviewPixmap()
{
    if (m_previewImage.isNull() || !m_previewLabel)
        return;

    QSize targetSize = m_previewLabel->contentsRect().size();
    if (targetSize.width() <= 0 || targetSize.height() <= 0)
        return;

    QPixmap scaled = QPixmap::fromImage(m_previewImage)
                         .scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_previewLabel->setPixmap(scaled);
}

void GeometryDialog::onSaveResult()
{
    if (m_previewImage.isNull())
        return;

    // 預設加上 _transformed 後綴，避免意外覆蓋原檔 (R5 / R6)
    QString defaultPath = "transformed.png";
    if (!m_sourceFilePath.isEmpty()) {
        QFileInfo info(m_sourceFilePath);
        defaultPath = info.dir().filePath(info.completeBaseName() + "_transformed.png");
    }

    QString savePath = QFileDialog::getSaveFileName(
        this, "另存幾何轉換結果", defaultPath,
        "PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)");

    // 使用者按取消：直接返回並維持預覽畫面 (R6)
    if (savePath.isEmpty())
        return;

    // 存檔失敗：提示錯誤不閃退 (R6)
    if (!m_previewImage.save(savePath)) {
        QMessageBox::warning(this, "儲存失敗", "無法將轉換結果寫入指定路徑，請檢查權限或副檔名。");
        return;
    }

    QMessageBox::information(this, "另存成功", "已將轉換結果儲存至：\n" + savePath);
}