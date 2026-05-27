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

private:
    Ui::MainWindow *ui;
    
    // UI 组件
    QLabel *videoLabel;
    QPushButton *openCameraBtn;
    QPushButton *closeCameraBtn;
    QPushButton *captureBtn;
    QPushButton *checkInBtn;
    QLabel *statusLabel;
    QLabel *timeLabel;
    QTableWidget *recentTable;
    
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
    const int RECOGNITION_COOLDOWN_MS = 3000; // 识别冷却时间（3秒）
    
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
};

#endif // MAINWINDOW_H
