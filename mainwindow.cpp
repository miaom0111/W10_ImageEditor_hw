#include "mainwindow.h"
#include "imagecanvas.h"
#include "imageprocessor.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QColorDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QImage>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <QToolButton>
#include "geometrydialog.h"
#include "histogramdialog.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(1100, 760);

    setupCentralWorkspace();
    createActions();
    createMenus();
    createToolBars();
    createStatusBarWidgets();

    setSaveState(SaveState::NoImage);
    updateActionStates();
    statusBar()->showMessage("就緒 — 請開啟一張圖片開始編輯");
}

void MainWindow::setupCentralWorkspace()
{
    canvas = new ImageCanvas(this);
    setCentralWidget(canvas);

    connect(canvas, &ImageCanvas::imageModified, this, &MainWindow::onImageModified);
    connect(canvas, &ImageCanvas::cropSelectionChanged, this, [this](bool hasSelection) {
        if (applyCropBtn)
            applyCropBtn->setEnabled(hasSelection);
        if (cancelCropBtn)
            cancelCropBtn->setEnabled(hasSelection);
    });
    connect(canvas, &ImageCanvas::cursorInfoChanged, this, [this](const QString &info) {
        if (mousePosLabel)
            mousePosLabel->setText(info.isEmpty() ? QStringLiteral(" ") : info);
    });
    connect(canvas, &ImageCanvas::mouseEventMessage, this, [this](const QString &message) {
        statusBar()->showMessage(message);
    });
}

void MainWindow::createActions()
{
    // --- File 類別 ---
    openAct = new QAction(style()->standardIcon(QStyle::SP_DialogOpenButton), "開啟(&O)...", this);
    openAct->setShortcut(QKeySequence::Open); // Ctrl+O
    openAct->setStatusTip("從本機開啟影像檔案");
    connect(openAct, &QAction::triggered, this, &MainWindow::openImage);

    saveAct = new QAction(style()->standardIcon(QStyle::SP_DialogSaveButton), "儲存(&S)", this);
    saveAct->setShortcut(QKeySequence::Save); // Ctrl+S
    saveAct->setStatusTip("儲存目前影像 (Ctrl+S)");
    connect(saveAct, &QAction::triggered, this, &MainWindow::saveImage);

    saveAsAct = new QAction("另存新檔(&A)...", this);
    saveAsAct->setShortcut(QKeySequence("Ctrl+Shift+S"));
    saveAsAct->setStatusTip("將目前影像另存為新檔案");
    connect(saveAsAct, &QAction::triggered, this, &MainWindow::saveAsImage);

    exitAct = new QAction(style()->standardIcon(QStyle::SP_DialogCloseButton), "離開(&X)", this);
    exitAct->setShortcut(QKeySequence::Quit); // Ctrl+Q
    exitAct->setStatusTip("關閉應用程式");
    connect(exitAct, &QAction::triggered, this, &QWidget::close);

    // --- 工具模式（單選互斥） ---
    panToolAct = new QAction(style()->standardIcon(QStyle::SP_ArrowRight), "檢視/移動(&V)", this);
    panToolAct->setShortcut(QKeySequence(Qt::Key_V));
    panToolAct->setCheckable(true);
    panToolAct->setChecked(true);
    panToolAct->setStatusTip("拖曳平移畫布，使用滑鼠滾輪縮放");

    brushToolAct = new QAction(style()->standardIcon(QStyle::SP_FileDialogDetailedView), "畫筆(&B)", this);
    brushToolAct->setShortcut(QKeySequence(Qt::Key_B));
    brushToolAct->setCheckable(true);
    brushToolAct->setStatusTip("在影像上自由繪製線條");

    cropToolAct = new QAction(style()->standardIcon(QStyle::SP_TitleBarMaxButton), "裁切(&C)", this);
    cropToolAct->setShortcut(QKeySequence(Qt::Key_C));
    cropToolAct->setCheckable(true);
    cropToolAct->setStatusTip("在畫布上拖曳框選欲保留的影像區域");

    toolGroup = new QActionGroup(this);
    toolGroup->addAction(panToolAct);
    toolGroup->addAction(brushToolAct);
    toolGroup->addAction(cropToolAct);
    toolGroup->setExclusive(true);
    connect(toolGroup, &QActionGroup::triggered, this, &MainWindow::onToolSelected);

    // --- Image 類別 ---
    flipHAct = new QAction(style()->standardIcon(QStyle::SP_ArrowLeft), "水平翻轉(&H)", this);
    flipHAct->setShortcut(QKeySequence("Ctrl+Shift+H"));
    flipHAct->setStatusTip("左右鏡像翻轉影像");
    connect(flipHAct, &QAction::triggered, this, &MainWindow::onFlipHorizontal);

    flipVAct = new QAction(style()->standardIcon(QStyle::SP_ArrowUp), "垂直翻轉(&F)", this);
    flipVAct->setShortcut(QKeySequence("Ctrl+Shift+V"));
    flipVAct->setStatusTip("上下鏡像翻轉影像");
    connect(flipVAct, &QAction::triggered, this, &MainWindow::onFlipVertical);

    geometryAct = new QAction(style()->standardIcon(QStyle::SP_BrowserReload), "幾何轉換(&G)...", this);
    geometryAct->setShortcut(QKeySequence("Ctrl+G"));
    geometryAct->setStatusTip("開啟獨立幾何轉換視窗（鏡射與任意角度旋轉）");
    connect(geometryAct, &QAction::triggered, this, &MainWindow::onOpenGeometryDialog);

    histogramAct = new QAction(style()->standardIcon(QStyle::SP_FileDialogInfoView), "灰階直方圖(&T)...", this);
    histogramAct->setShortcut(QKeySequence("Ctrl+H"));
    histogramAct->setStatusTip("檢視目前影像的灰階直方圖分布");
    connect(histogramAct, &QAction::triggered, this, &MainWindow::onOpenHistogramDialog);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu("檔案(&F)");
    fileMenu->addAction(openAct);
    fileMenu->addAction(saveAct);
    fileMenu->addAction(saveAsAct);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    QMenu *editMenu = menuBar()->addMenu("編輯(&E)");
    editMenu->addAction(panToolAct);
    editMenu->addAction(brushToolAct);

    QMenu *imageMenu = menuBar()->addMenu("影像(&I)");
    imageMenu->addAction(cropToolAct);
    imageMenu->addSeparator();
    imageMenu->addAction(flipHAct);
    imageMenu->addAction(flipVAct);
    imageMenu->addAction(geometryAct);
    imageMenu->addSeparator();
    imageMenu->addAction(histogramAct);
}

void MainWindow::createToolBars()
{
    // 1. 主要工具列
    QToolBar *mainToolBar = addToolBar("主要工具列");
    mainToolBar->setMovable(false);
    mainToolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    mainToolBar->addAction(openAct);
    mainToolBar->addAction(saveAct);
    mainToolBar->addSeparator();
    mainToolBar->addAction(panToolAct);
    mainToolBar->addAction(brushToolAct);
    mainToolBar->addAction(cropToolAct);
    mainToolBar->addSeparator();
    auto *flipMenu = new QMenu(this);
    flipMenu->addAction(flipHAct);
    flipMenu->addAction(flipVAct);

    flipMenuBtn = new QToolButton(this);
    flipMenuBtn->setIcon(style()->standardIcon(QStyle::SP_ArrowLeft));
    flipMenuBtn->setText("翻轉");
    flipMenuBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    flipMenuBtn->setPopupMode(QToolButton::InstantPopup);
    flipMenuBtn->setMenu(flipMenu);
    flipMenuBtn->setStatusTip("選擇水平翻轉或垂直翻轉影像");
    mainToolBar->addWidget(flipMenuBtn);

    mainToolBar->addAction(geometryAct);

    addToolBarBreak();

    // 2. 畫筆屬性列（切換至畫筆模式時顯示）
    brushOptionsBar = addToolBar("畫筆選項");
    brushOptionsBar->setMovable(false);

    brushOptionsBar->addWidget(new QLabel("  畫筆顏色：", this));
    colorBtn = new QPushButton("選擇顏色", this);
    colorBtn->setFixedHeight(26);
    connect(colorBtn, &QPushButton::clicked, this, &MainWindow::onChooseBrushColor);
    brushOptionsBar->addWidget(colorBtn);
    updateBrushColorButton();

    brushOptionsBar->addWidget(new QLabel("   筆刷粗細：", this));
    widthSlider = new QSlider(Qt::Horizontal, this);
    widthSlider->setRange(1, 50);
    widthSlider->setValue(canvas->brushWidth());
    widthSlider->setFixedWidth(150);
    connect(widthSlider, &QSlider::valueChanged, this, &MainWindow::onBrushWidthChanged);
    brushOptionsBar->addWidget(widthSlider);

    widthValueLabel = new QLabel(QString(" %1 px").arg(canvas->brushWidth()), this);
    widthValueLabel->setFixedWidth(48);
    brushOptionsBar->addWidget(widthValueLabel);
    brushOptionsBar->setVisible(false);

    // 3. 裁切屬性列（切換至裁切模式時顯示）
    cropOptionsBar = addToolBar("裁切選項");
    cropOptionsBar->setMovable(false);

    cropOptionsBar->addWidget(new QLabel("  請在圖片上拖曳框選裁切範圍： ", this));
    applyCropBtn = new QPushButton("套用裁切", this);
    applyCropBtn->setEnabled(false);
    connect(applyCropBtn, &QPushButton::clicked, this, &MainWindow::onApplyCrop);
    cropOptionsBar->addWidget(applyCropBtn);

    cancelCropBtn = new QPushButton("取消選取", this);
    cancelCropBtn->setEnabled(false);
    connect(cancelCropBtn, &QPushButton::clicked, this, &MainWindow::onCancelCrop);
    cropOptionsBar->addWidget(cancelCropBtn);
    cropOptionsBar->setVisible(false);
}

void MainWindow::createStatusBarWidgets()
{
    mousePosTitleLabel = new QLabel(QStringLiteral("指標位置:"), this);
    mousePosTitleLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar()->addPermanentWidget(mousePosTitleLabel);

    mousePosLabel = new QLabel(QStringLiteral(" "), this);
    mousePosLabel->setMinimumWidth(210);
    mousePosLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    statusBar()->addPermanentWidget(mousePosLabel);

    saveStatusLabel = new QLabel(this);
    saveStatusLabel->setMinimumWidth(110);
    saveStatusLabel->setAlignment(Qt::AlignCenter);
    statusBar()->addPermanentWidget(saveStatusLabel);
}

void MainWindow::updateActionStates()
{
    bool hasImg = canvas->hasImage();
    saveAct->setEnabled(hasImg);
    saveAsAct->setEnabled(hasImg);
    brushToolAct->setEnabled(hasImg);
    cropToolAct->setEnabled(hasImg);
    flipHAct->setEnabled(hasImg);
    flipVAct->setEnabled(hasImg);
    if (flipMenuBtn)
        flipMenuBtn->setEnabled(hasImg);
    geometryAct->setEnabled(hasImg);
    histogramAct->setEnabled(hasImg);
}

void MainWindow::setSaveState(SaveState state)
{
    saveState = state;
    QString fileName = currentFilePath.isEmpty() ? "未命名" : QFileInfo(currentFilePath).fileName();

    switch (saveState) {
    case SaveState::NoImage:
        setWindowTitle("Qt Image Editor");
        setWindowModified(false);
        saveStatusLabel->setText("尚未開啟影像");
        saveStatusLabel->setStyleSheet(
            "QLabel { color: #666666; padding: 2px 10px; font-weight: bold; }");
        break;

    case SaveState::Saved:
        setWindowTitle(QString("Qt Image Editor - %1[*]").arg(fileName));
        setWindowModified(false);
        saveStatusLabel->setText("● 已儲存");
        saveStatusLabel->setStyleSheet(
            "QLabel { background-color: #E6F4EA; color: #137333; border: 1px solid #A8DAB5; "
            "border-radius: 4px; padding: 2px 10px; font-weight: bold; }");
        break;

    case SaveState::Unsaved:
        setWindowTitle(QString("Qt Image Editor - %1[*]").arg(fileName));
        setWindowModified(true);
        saveStatusLabel->setText("● 未儲存");
        saveStatusLabel->setStyleSheet(
            "QLabel { background-color: #FCE8E6; color: #C5221F; border: 1px solid #F6AEA9; "
            "border-radius: 4px; padding: 2px 10px; font-weight: bold; }");
        break;
    }
}

void MainWindow::updateBrushColorButton()
{
    QColor c = canvas->brushColor();
    // 依背景亮度自動切換按鈕字色，確保文字清晰
    QString textColor = (c.lightness() < 128) ? "#FFFFFF" : "#000000";
    colorBtn->setStyleSheet(
        QString("QPushButton { background-color: %1; color: %2; border: 1px solid #555; "
                "border-radius: 3px; padding: 2px 10px; font-weight: bold; }")
            .arg(c.name(), textColor));
}

bool MainWindow::confirmDiscardUnsaved()
{
    if (saveState != SaveState::Unsaved)
        return true;

    auto reply = QMessageBox::warning(
        this,
        "尚未儲存變更",
        "目前影像有尚未儲存的修改，要先儲存嗎？",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (reply == QMessageBox::Save)
        return saveImage();
    return reply == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmDiscardUnsaved()) {
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::openImage()
{
    if (!confirmDiscardUnsaved())
        return;

    QString filePath = QFileDialog::getOpenFileName(
        this, "開啟影像", QString(),
        "影像檔案 (*.png *.jpg *.jpeg *.bmp);;所有檔案 (*.*)");

    if (filePath.isEmpty())
        return;

    QImage loaded;
    if (!loaded.load(filePath)) {
        QMessageBox::warning(this, "開啟失敗", "無法讀取所選的影像檔案。");
        return;
    }

    currentFilePath = filePath;
    canvas->setImage(loaded, true);

    // 開新圖時切回檢視模式
    panToolAct->setChecked(true);
    onToolSelected(panToolAct);

    updateActionStates();
    setSaveState(SaveState::Saved);

    statusBar()->showMessage(
        QString("已載入：%1 (%2 x %3)")
            .arg(filePath)
            .arg(loaded.width())
            .arg(loaded.height()));
}

bool MainWindow::saveImage()
{
    if (!canvas->hasImage())
        return false;

    if (currentFilePath.isEmpty())
        return saveAsImage();

    if (!canvas->image().save(currentFilePath)) {
        QMessageBox::warning(this, "儲存失敗", "無法寫入原始檔案，請改用另存新檔。");
        return false;
    }

    setSaveState(SaveState::Saved);
    statusBar()->showMessage("已儲存：" + currentFilePath, 4000);
    return true;
}

bool MainWindow::saveAsImage()
{
    if (!canvas->hasImage())
        return false;

    QString defaultPath = currentFilePath.isEmpty() ? "output.png" : currentFilePath;
    QString filePath = QFileDialog::getSaveFileName(
        this, "另存新檔", defaultPath,
        "PNG 影像 (*.png);;JPEG 影像 (*.jpg *.jpeg);;BMP 影像 (*.bmp)");

    if (filePath.isEmpty())
        return false;

    if (!canvas->image().save(filePath)) {
        QMessageBox::warning(this, "儲存失敗", "無法將影像寫入指定路徑。");
        return false;
    }

    currentFilePath = filePath;
    setSaveState(SaveState::Saved);
    statusBar()->showMessage("已另存至：" + filePath, 4000);
    return true;
}

void MainWindow::onToolSelected(QAction *action)
{
    if (action == panToolAct) {
        canvas->setToolMode(ImageCanvas::ToolMode::Pan);
        brushOptionsBar->setVisible(false);
        cropOptionsBar->setVisible(false);
        statusBar()->showMessage("目前模式：檢視 / 移動（滑鼠左鍵拖曳、滾輪縮放）");
    } else if (action == brushToolAct) {
        canvas->setToolMode(ImageCanvas::ToolMode::Brush);
        brushOptionsBar->setVisible(true);
        cropOptionsBar->setVisible(false);
        statusBar()->showMessage("目前模式：畫筆（左鍵拖曳繪圖）");
    } else if (action == cropToolAct) {
        canvas->setToolMode(ImageCanvas::ToolMode::Crop);
        brushOptionsBar->setVisible(false);
        cropOptionsBar->setVisible(true);
        statusBar()->showMessage("目前模式：裁切（在畫布上拉出矩形框後點擊「套用裁切」）");
    }
}

void MainWindow::onFlipHorizontal()
{
    if (!canvas->hasImage())
        return;

    QImage result = ImageProcessor::flipHorizontal(canvas->image());
    canvas->setImage(result, false);
    setSaveState(SaveState::Unsaved);
    statusBar()->showMessage("已執行水平翻轉", 3000);
}

void MainWindow::onFlipVertical()
{
    if (!canvas->hasImage())
        return;

    QImage result = ImageProcessor::flipVertical(canvas->image());
    canvas->setImage(result, false);
    setSaveState(SaveState::Unsaved);
    statusBar()->showMessage("已執行垂直翻轉", 3000);
}

void MainWindow::onChooseBrushColor()
{
    QColor chosen = QColorDialog::getColor(canvas->brushColor(), this, "選擇畫筆顏色");
    if (chosen.isValid()) {
        canvas->setBrushColor(chosen);
        updateBrushColorButton();
    }
}

void MainWindow::onBrushWidthChanged(int width)
{
    canvas->setBrushWidth(width);
    widthValueLabel->setText(QString(" %1 px").arg(width));
}

void MainWindow::onApplyCrop()
{
    if (!canvas->hasImage() || !canvas->hasCropSelection())
        return;

    QRect rect = canvas->cropRect();
    QImage result = ImageProcessor::crop(canvas->image(), rect);
    canvas->setImage(result, true);
    setSaveState(SaveState::Unsaved);

    statusBar()->showMessage(
        QString("已裁切影像，新尺寸：%1 x %2").arg(result.width()).arg(result.height()), 4000);
}

void MainWindow::onCancelCrop()
{
    canvas->clearCropSelection();
    statusBar()->showMessage("已取消裁切選取", 2000);
}

void MainWindow::onImageModified()
{
    if (saveState != SaveState::Unsaved) {
        setSaveState(SaveState::Unsaved);
    }
}
void MainWindow::onOpenGeometryDialog()
{
    if (!canvas->hasImage())
        return;

    GeometryDialog dialog(canvas->image(), currentFilePath, this);
    if (dialog.exec() == QDialog::Accepted) {
        canvas->setImage(dialog.resultImage(), true);
        setSaveState(SaveState::Unsaved);
        statusBar()->showMessage("已將幾何轉換結果套用至主視窗", 4000);
    }
}

void MainWindow::onOpenHistogramDialog()
{
    if (!canvas->hasImage())
        return;

    HistogramDialog dialog(canvas->image(), this);
    dialog.exec();
}