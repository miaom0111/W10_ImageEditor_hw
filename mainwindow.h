#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QAction;
class QActionGroup;
class QCloseEvent;
class QLabel;
class QPushButton;
class QSlider;
class QToolBar;
class QToolButton;
class ImageCanvas;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum class SaveState {
        NoImage,
        Saved,
        Unsaved
    };

    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void openImage();
    bool saveImage();
    bool saveAsImage();
    void onToolSelected(QAction *action);
    void onFlipHorizontal();
    void onFlipVertical();
    void onChooseBrushColor();
    void onBrushWidthChanged(int width);
    void onApplyCrop();
    void onCancelCrop();
    void onImageModified();
    void onOpenGeometryDialog();
    void onOpenHistogramDialog();

private:
    void setupCentralWorkspace();
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBarWidgets();
    void updateActionStates();
    void setSaveState(SaveState state);
    void updateBrushColorButton();
    bool confirmDiscardUnsaved();

    ImageCanvas *canvas = nullptr;
    QString currentFilePath;
    SaveState saveState = SaveState::NoImage;

    // File Actions
    QAction *openAct = nullptr;
    QAction *saveAct = nullptr;
    QAction *saveAsAct = nullptr;
    QAction *exitAct = nullptr;

    // Tool Actions (互斥模式)
    QActionGroup *toolGroup = nullptr;
    QAction *panToolAct = nullptr;
    QAction *brushToolAct = nullptr;
    QAction *cropToolAct = nullptr;

    // Image Actions
    QAction *flipHAct = nullptr;
    QAction *flipVAct = nullptr;
    QToolButton *flipMenuBtn = nullptr;
    QAction *geometryAct = nullptr;
    QAction *histogramAct = nullptr;

    // 動態選項工具列（依畫筆／裁切切換顯示）
    QToolBar *brushOptionsBar = nullptr;
    QPushButton *colorBtn = nullptr;
    QSlider *widthSlider = nullptr;
    QLabel *widthValueLabel = nullptr;

    QToolBar *cropOptionsBar = nullptr;
    QPushButton *applyCropBtn = nullptr;
    QPushButton *cancelCropBtn = nullptr;

    // 右下角常駐滑鼠位置／像素資訊與「已儲存 / 未儲存」狀態標籤
    QLabel *mousePosTitleLabel = nullptr;
    QLabel *mousePosLabel = nullptr;
    QLabel *saveStatusLabel = nullptr;
};

#endif // MAINWINDOW_H