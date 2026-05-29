#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QStatusBar>
#include <QMenuBar>
#include <QToolBar>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QTableWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QDateTimeEdit>
#include <QMessageBox>
#include <QAction>
#include <QActionGroup>

#include "facedetector.h"
#include "facerecognizer.h"
#include "databasemanager.h"
#include "employeemanager.h"
#include "attendancewidget.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 签到模式枚举
    enum class CheckMode {
        Manual,  // 手动模式：用户点击按钮确认
        Auto     // 自动模式：检测到人脸后自动执行
    };

private slots:
    void openCamera();
    void closeCamera();
    void captureFrame();
    void updateFrame();
    void checkInAttendance();
    void showEmployeeManager();
    void showAttendanceWidget();
    void onFaceDetected(int employeeId, double confidence);
    void autoCheckIn();

    // 模式切换槽函数
    void setManualMode();  // 切换到手动模式
    void setAutoMode();    // 切换到自动模式

private:
    Ui::MainWindow *ui;
    
    // UI 组件
    QLabel *videoLabel;
    QPushButton *openCameraBtn;
    QPushButton *closeCameraBtn;
    QPushButton *captureBtn;
    QPushButton *checkInBtn;
    QPushButton *checkOutBtn;
    QLabel *statusLabel;
    QLabel *timeLabel;
    QLabel *modeStatusLabel; // 模式状态显示标签
    QTableWidget *recentTable;
    
    // 菜单项（用于模式切换）
    QAction *manualModeAction;
    QAction *autoModeAction;
    
    // 核心组件
    cv::VideoCapture camera;
    FaceDetector faceDetector;
    FaceRecognizer faceRecognizer;
    
    // 定时器用于视频帧更新
    QTimer *frameTimer;
    QTimer *autoCheckInTimer; // 自动打卡定时器
    
    // 状态变量
    bool isCameraOpen = false;
    bool isDetecting = true;
    int currentEmployeeId = -1;
    double lastConfidence = 0.0;
    QDateTime lastRecognizedTime;
    const int RECOGNITION_COOLDOWN_MS = 3000;
    CheckMode currentCheckMode = CheckMode::Manual;
    
    // 识别稳定性机制：防止快速切换导致按钮闪烁
    int unrecognizedFrameCount = 0;
    const int UNRECOGNIZED_THRESHOLD = 10;
    
    // 识别模式显示文本（YuNet+SFace 引擎信息）
    QString recognitionModeText;
    
    // 初始化函数
    void setupUI();
    void setupMenuBar();
    void setupToolbar();
    void setupCentralWidget();
    void setupConnections();
    bool initializeSystem();
    
    // 辅助函数
    cv::Mat processFrame(const cv::Mat& frame);
    QImage cvMatToQImage(const cv::Mat& mat);
    void updateStatusMessage(const QString& message);
    void updateRecentRecords();
    void drawFaceInfo(cv::Mat& frame, const cv::Rect& faceRect, int label, double confidence);
    void drawChineseTextOnImage(QImage& image);
    
    // 签到/签退槽函数
    void checkOutAttendance();
    void updateCheckButtonsState();

    // 人脸显示信息结构（用于支持中文渲染）
    struct FaceDisplayInfo {
        cv::Rect faceRect;
        std::string name;
        double confidence;
        bool isRecognized;
    };
    std::vector<FaceDisplayInfo> currentFaceInfos;

    // 模式相关辅助函数
    void initializeModeUI();      // 初始化模式相关UI
    void updateModeDisplay();     // 更新模式显示
};

#endif // MAINWINDOW_H
