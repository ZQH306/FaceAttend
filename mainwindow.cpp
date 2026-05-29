#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QHeaderView>
#include <QPainter>
#include <QFontMetrics>
#include <QCoreApplication>
#include <QtSql/QtSql>

namespace {
QString findProjectRoot()
{
    QDir dir(QCoreApplication::applicationDirPath());
    while (!dir.isRoot()) {
        if (dir.exists("models")) {
            return dir.absolutePath();
        }
        dir.cdUp();
    }
    return QCoreApplication::applicationDirPath();
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    
    // 初始化系统
    if (!initializeSystem()) {
        QMessageBox::critical(this, "错误", "系统初始化失败！\n请检查数据库和模型文件。");
        exit(1);
    }
    
    // 设置界面
    setupUI();
    setupMenuBar();
    setupToolbar();
    setupCentralWidget();
    setupConnections();
    
    // 启动时间更新定时器
    QTimer *timeTimer = new QTimer(this);
    connect(timeTimer, &QTimer::timeout, [this]() {
        timeLabel->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss dddd"));
    });
    timeTimer->start(1000);
    
    // 初始化模式切换UI（必须在所有UI设置完成后调用）
    initializeModeUI();
    
    updateStatusMessage("系统就绪 - 请打开摄像头开始使用");
}

MainWindow::~MainWindow()
{
    closeCamera();
    delete ui;
}

bool MainWindow::initializeSystem()
{
    qDebug() << "Initializing system with YuNet + SFace...";
    
    // 1. 初始化数据库
    if (!DatabaseManager::instance().initialize()) {
        qCritical() << "Failed to initialize database";
        return false;
    }
    
    // 2. 定位模型文件目录
    QString modelDir = findProjectRoot() + "/models";
    
    QDir modelsDir(modelDir);
    
    if (!modelsDir.exists()) {
        qCritical() << "[SYSTEM] ❌ 错误：未找到 models 目录";
        qCritical() << "[SYSTEM] 模型文件是系统的必需组件";
        qCritical() << "[SYSTEM] 请确保以下文件存在于:" << modelDir;
        qCritical() << "[SYSTEM]   - yunet.onnx (人脸检测)";
        qCritical() << "[SYSTEM]   - face_recognizer_fast.onnx (SFace识别)";
        
        QMessageBox::critical(this, "致命错误", 
            "❌ 无法找到模型文件目录！\n\n"
            "系统需要 YuNet + SFace 模型才能运行。\n\n"
            "请确保 models/ 目录包含:\n"
            "• yunet.onnx (人脸检测)\n"
            "• face_recognizer_fast.onnx (SFace识别)\n\n"
            "模型目录: " + modelDir);
        return false;
    }
    
    // 3. 初始化 YuNet 人脸检测器
    QString yunetPath = modelDir + "/yunet.onnx";
    if (!QFile::exists(yunetPath)) {
        QMessageBox::critical(this, "致命错误",
            "❌ 缺少 yunet.onnx 模型！\n\n"
            "YuNet 是人脸检测的必需组件。\n\n"
            "请从 OpenCV Zoo 下载:\n"
            "https://github.com/opencv/opencv_zoo/tree/master/models/face_detection_yunet\n\n"
            "放置到: " + yunetPath);
        return false;
    }
    
    if (!faceDetector.loadModel(yunetPath.toStdString())) {
        QMessageBox::critical(this, "致命错误",
            "❌ YuNet 检测器初始化失败！\n\n"
            "可能原因: 模型文件损坏");
        return false;
    }
    
    qDebug() << "[SYSTEM] ✅ YuNet 人脸检测器初始化成功";
    
    // 4. 初始化 SFace 人脸识别器
    QString sfacePath = modelDir + "/face_recognizer_fast.onnx";
    if (!QFile::exists(sfacePath)) {
        QMessageBox::critical(this, "致命错误",
            "❌ 缺少 face_recognizer_fast.onnx (SFace) 模型！\n\n"
            "SFace 是人脸识别的必需组件。\n\n"
            "请从 OpenCV Zoo 下载:\n"
            "https://github.com/opencv/opencv_zoo/tree/master/models/face_recognition_sface\n\n"
            "放置到: " + sfacePath);
        return false;
    }
    
    if (!faceRecognizer.initializeRecognizer(sfacePath.toStdString())) {
        QMessageBox::critical(this, "致命错误",
            "❌ SFace 识别器初始化失败！\n\n"
            "可能原因: 模型文件损坏");
        return false;
    }
    
    qDebug() << "[SYSTEM] ✅ SFace 人脸识别器初始化成功 (LFW: 99.60%)";
    
    QString projectRoot = findProjectRoot();
    QString existingModelPath = projectRoot + "/face_model.yml";

    qDebug() << "========== DATA PATHS ==========";
    qDebug() << "[PATH] App dir     :" << QCoreApplication::applicationDirPath();
    qDebug() << "[PATH] Project root:" << projectRoot;
    qDebug() << "[PATH] Database    :" << projectRoot + "/attendance.db";
    qDebug() << "[PATH] Faces dir   :" << projectRoot + "/faces";
    qDebug() << "[PATH] Photos dir  :" << projectRoot + "/photos";
    qDebug() << "[PATH] Model file  :" << existingModelPath;
    qDebug() << "================================";
    
    if (QFile::exists(existingModelPath)) {
        if (!faceRecognizer.loadModel(existingModelPath.toStdString())) {
            qWarning() << "Could not load existing model, starting fresh";
        } else {
            qDebug() << "Loaded existing employee data";
        }
    }
    
    // 标记检测器已就绪
    faceRecognizer.initializeDetector(yunetPath.toStdString());
    
    // 设置识别模式显示文本
    recognitionModeText = QString::fromUtf8("🧠 YuNet+SFace (99.6%)");
    
    qDebug() << "System initialized successfully with YuNet + SFace";
    
    return true;
}

void MainWindow::setupUI()
{
    setStyleSheet(R"(
        QMainWindow {
            background-color: #f0f0f0;
        }
        QLabel#videoLabel {
            border: 2px solid #3498db;
            background-color: #000;
        }
        QPushButton {
            padding: 8px 16px;
            font-size: 14px;
            border-radius: 5px;
            background-color: #3498db;
            color: white;
            border: none;
        }
        QPushButton:hover {
            background-color: #2980b9;
        }
        QPushButton:pressed {
            background-color: #1c6ea4;
        }
        QPushButton:disabled {
            background-color: #bdc3c7;
        }
        QPushButton#checkInBtn {
            background-color: #27ae60;
            font-size: 16px;
            font-weight: bold;
            padding: 12px 24px;
        }
        QPushButton#checkInBtn:hover {
            background-color: #229954;
        }
        QTableWidget {
            gridline-color: #d0d0d0;
            border: 1px solid #ccc;
            border-radius: 5px;
        }
        QHeaderView::section {
            background-color: #3498db;
            color: white;
            padding: 8px;
            border: none;
            font-weight: bold;
        }
        QGroupBox {
            font-weight: bold;
            border: 2px solid #3498db;
            border-radius: 5px;
            margin-top: 10px;
            padding-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px;
        }
    )");
}

void MainWindow::setupMenuBar()
{
    // 文件菜单
    QMenu *fileMenu = menuBar()->addMenu("文件(&F)");
    fileMenu->addAction("人员管理(&M)", this, &MainWindow::showEmployeeManager, Qt::CTRL + Qt::Key_M);
    fileMenu->addSeparator();
    fileMenu->addAction("退出(&Q)", this, &QWidget::close, Qt::CTRL + Qt::Key_Q);

    // 视图菜单
    QMenu *viewMenu = menuBar()->addMenu("视图(&V)");
    viewMenu->addAction("考勤记录(&A)", this, &MainWindow::showAttendanceWidget, Qt::CTRL + Qt::Key_A);

    // 模式切换菜单
    QMenu *modeMenu = menuBar()->addMenu("签到模式(&M)");
    
    manualModeAction = modeMenu->addAction("🔘 手动模式", this, &MainWindow::setManualMode);
    manualModeAction->setCheckable(true);
    manualModeAction->setChecked(true); // 默认选中手动模式
    
    autoModeAction = modeMenu->addAction("⚡ 自动模式", this, &MainWindow::setAutoMode);
    autoModeAction->setCheckable(true);
    
    // 使用QActionGroup实现互斥选择
    QActionGroup *modeGroup = new QActionGroup(this);
    modeGroup->addAction(manualModeAction);
    modeGroup->addAction(autoModeAction);
    
    modeMenu->addSeparator();
    modeMenu->addAction("ℹ️ 模式说明", [this]() {
        QMessageBox::information(this, "模式说明",
            "<h3>签到模式说明</h3>"
            "<p><b>🔘 手动模式（推荐）</b></p>"
            "<ul>"
            "<li>检测到人脸后，需要手动点击按钮确认</li>"
            "<li>避免误操作，适合正式考勤场景</li>"
            "<li>默认模式</li>"
            "</ul>"
            "<p><b>⚡ 自动模式</b></p>"
            "<ul>"
            "<li>检测到人脸后3秒自动执行签到/签退</li>"
            "<li>适合快速通行场景</li>"
            "<li>⚠️ 注意：可能导致误操作</li>"
            "</ul>");
    });

    // 帮助菜单
    QMenu *helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("关于(&About)", [this]() {
        QMessageBox::about(this, "关于",
            "<h2>人脸考勤系统 v1.1</h2>"
            "<p>基于 Qt + OpenCV 开发</p>"
            "<p>功能：</p>"
            "<ul>"
            "<li>实时人脸检测与识别</li>"
            "<li>自动/手动打卡</li>"
            "<li>人员信息管理</li>"
            "<li>考勤记录统计</li>"
            "</ul>");
    });
}

void MainWindow::setupToolbar()
{
    QToolBar *toolbar = addToolBar("主工具栏");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

    QAction *openCameraAction = toolbar->addAction("打开摄像头");
    openCameraAction->setToolTip("打开摄像头 (F1)");
    connect(openCameraAction, &QAction::triggered, this, &MainWindow::openCamera);

    QAction *closeCameraAction = toolbar->addAction("关闭摄像头");
    closeCameraAction->setToolTip("关闭摄像头 (F2)");
    connect(closeCameraAction, &QAction::triggered, this, &MainWindow::closeCamera);

    toolbar->addSeparator();

    QAction *captureAction = toolbar->addAction("拍照");
    captureAction->setToolTip("拍照保存 (Space)");
    connect(captureAction, &QAction::triggered, this, &MainWindow::captureFrame);

    QAction *employeeAction = toolbar->addAction("人员管理");
    employeeAction->setToolTip("打开人员管理窗口");
    connect(employeeAction, &QAction::triggered, this, &MainWindow::showEmployeeManager);

    QAction *attendanceAction = toolbar->addAction("考勤记录");
    attendanceAction->setToolTip("查看考勤记录");
    connect(attendanceAction, &QAction::triggered, this, &MainWindow::showAttendanceWidget);
}

void MainWindow::setupCentralWidget()
{
    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    // 左侧：视频显示区域
    QVBoxLayout *leftLayout = new QVBoxLayout();

    videoLabel = new QLabel(this);
    videoLabel->setObjectName("videoLabel");
    videoLabel->setMinimumSize(640, 480);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setText("点击\"打开摄像头\"按钮启动视频");
    videoLabel->setStyleSheet("font-size: 18px; color: #666;");
    leftLayout->addWidget(videoLabel);

    // 控制按钮区域
    QHBoxLayout *controlLayout = new QHBoxLayout();

    openCameraBtn = new QPushButton("📷 打开摄像头", this);
    openCameraBtn->setShortcut(Qt::Key_F1);
    controlLayout->addWidget(openCameraBtn);

    closeCameraBtn = new QPushButton("⏹ 关闭摄像头", this);
    closeCameraBtn->setShortcut(Qt::Key_F2);
    closeCameraBtn->setEnabled(false);
    controlLayout->addWidget(closeCameraBtn);

    captureBtn = new QPushButton("📸 拍照", this);
    captureBtn->setShortcut(Qt::Key_Space);
    captureBtn->setEnabled(false);
    controlLayout->addWidget(captureBtn);

    checkInBtn = new QPushButton("✅ 签到打卡", this);
    checkInBtn->setObjectName("checkInBtn");
    checkInBtn->setEnabled(false);
    controlLayout->addWidget(checkInBtn);

    // 签退打卡按钮
    checkOutBtn = new QPushButton("🚪 签退下班", this);
    checkOutBtn->setObjectName("checkOutBtn");
    checkOutBtn->setStyleSheet(
        "QPushButton#checkOutBtn {"
        "   background-color: #e74c3c;"
        "   color: white;"
        "   border: none;"
        "   padding: 10px 20px;"
        "   border-radius: 5px;"
        "   font-weight: bold;"
        "   font-size: 14px;"
        "}"
        "QPushButton#checkOutBtn:hover {"
        "   background-color: #c0392b;"
        "}"
        "QPushButton#checkOutBtn:disabled {"
        "   background-color: #bdc3c7;"
        "}"
    );
    checkOutBtn->setEnabled(false);
    controlLayout->addWidget(checkOutBtn);

    leftLayout->addLayout(controlLayout);

    mainLayout->addLayout(leftLayout, 7);

    // 右侧：信息和记录区域
    QVBoxLayout *rightLayout = new QVBoxLayout();

    // 状态显示组
    QGroupBox *statusGroup = new QGroupBox("当前状态", this);
    QVBoxLayout *statusLayout = new QVBoxLayout(statusGroup);

    timeLabel = new QLabel(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss dddd"), this);
    timeLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50; padding: 10px;");
    timeLabel->setAlignment(Qt::AlignCenter);
    statusLayout->addWidget(timeLabel);

    statusLabel = new QLabel("等待打开摄像头...", this);
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("font-size: 14px; color: #555; padding: 10px; background-color: #fff; border-radius: 5px;");
    statusLayout->addWidget(statusLabel);

    rightLayout->addWidget(statusGroup);

    // 最近考勤记录组
    QGroupBox *recordsGroup = new QGroupBox("今日考勤记录", this);
    QVBoxLayout *recordsLayout = new QVBoxLayout(recordsGroup);

    recentTable = new QTableWidget(this);
    recentTable->setColumnCount(4);
    recentTable->setHorizontalHeaderLabels({"姓名", "部门", "签到时间", "状态"});
    recentTable->horizontalHeader()->setStretchLastSection(true);
    recentTable->verticalHeader()->setVisible(false);
    recentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    recentTable->setAlternatingRowColors(true);
    recordsLayout->addWidget(recentTable);

    rightLayout->addWidget(recordsGroup);

    mainLayout->addLayout(rightLayout, 3);

    centralWidget->setLayout(mainLayout);
    setCentralWidget(centralWidget);

    // 初始化最近记录表格
    updateRecentRecords();
}

void MainWindow::setupConnections()
{
    // 摄像头控制
    connect(openCameraBtn, &QPushButton::clicked, this, &MainWindow::openCamera);
    connect(closeCameraBtn, &QPushButton::clicked, this, &MainWindow::closeCamera);
    connect(captureBtn, &QPushButton::clicked, this, &MainWindow::captureFrame);
    connect(checkInBtn, &QPushButton::clicked, this, &MainWindow::checkInAttendance);
    connect(checkOutBtn, &QPushButton::clicked, this, &MainWindow::checkOutAttendance); // 签退按钮连接

    // 视频帧更新定时器
    frameTimer = new QTimer(this);
    connect(frameTimer, &QTimer::timeout, this, &MainWindow::updateFrame);

    // 自动打卡定时器（检测到人脸后延迟打卡）
    autoCheckInTimer = new QTimer(this);
    autoCheckInTimer->setSingleShot(true);
    connect(autoCheckInTimer, &QTimer::timeout, this, &MainWindow::autoCheckIn);
}

void MainWindow::openCamera()
{
    if (isCameraOpen) {
        QMessageBox::information(this, "提示", "摄像头已经处于打开状态！");
        return;
    }

    camera.open(0);
    if (!camera.isOpened()) {
        QMessageBox::critical(this, "错误", "无法打开摄像头！\n\n可能原因：\n1. 摄像头被其他程序占用\n2. 摄像头驱动未安装\n3. 权限不足");
        return;
    }

    isCameraOpen = true;

    // 更新 UI 状态
    openCameraBtn->setEnabled(false);
    closeCameraBtn->setEnabled(true);
    captureBtn->setEnabled(true);
    checkInBtn->setEnabled(true);

    // 获取摄像头信息
    int width = camera.get(cv::CAP_PROP_FRAME_WIDTH);
    int height = camera.get(cv::CAP_PROP_FRAME_HEIGHT);
    double fps = camera.get(cv::CAP_PROP_FPS);

    qDebug() << "Camera opened - Resolution:" << width << "x" << height << "FPS:" << fps;
    updateStatusMessage(QString("摄像头已开启 - 分辨率: %1x%2 | 帧率: %3 FPS").arg(width).arg(height).arg(fps));

    // 开始读取视频帧
    frameTimer->start(33); // 约30 FPS
}

void MainWindow::closeCamera()
{
    if (!isCameraOpen) {
        return;
    }

    frameTimer->stop();
    camera.release();
    isCameraOpen = false;

    // 更新 UI 状态
    openCameraBtn->setEnabled(true);
    closeCameraBtn->setEnabled(false);
    captureBtn->setEnabled(false);
    checkInBtn->setEnabled(false);

    videoLabel->setText("摄像头已关闭");
    videoLabel->clear(); // 清除最后一帧图像

    currentEmployeeId = -1;
    lastConfidence = 0.0;
    unrecognizedFrameCount = 0;

    updateStatusMessage("摄像头已关闭");
}

void MainWindow::captureFrame()
{
    if (!isCameraOpen) {
        QMessageBox::warning(this, "警告", "请先打开摄像头！");
        return;
    }

    cv::Mat frame;
    camera.read(frame);

    if (frame.empty()) {
        QMessageBox::warning(this, "警告", "无法捕获画面！");
        return;
    }

    QString projectRoot = findProjectRoot();
    QString photosDir = projectRoot + "/photos";
    QDir().mkpath(photosDir);
    
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString filename = QString("%1/capture_%2.jpg").arg(photosDir).arg(timestamp);

    qDebug() << "[PATH] Capturing photo to:" << filename;

    bool success = imwrite(filename.toStdString(), frame);
    if (success) {
        updateStatusMessage(QString("照片已保存: %1").arg(filename));
        QMessageBox::information(this, "成功", QString("照片已保存至:\n%1").arg(filename));
    } else {
        QMessageBox::warning(this, "失败", "保存照片失败！");
    }
}

void MainWindow::updateFrame()
{
    if (!isCameraOpen || !camera.isOpened()) {
        return;
    }

    cv::Mat frame;
    camera.read(frame);

    if (frame.empty()) {
        return;
    }

    // 清空上一帧的人脸信息
    currentFaceInfos.clear();

    // 处理帧（人脸检测和识别）
    cv::Mat processedFrame = processFrame(frame);

    // 转换为 QImage 并显示
    QImage image = cvMatToQImage(processedFrame);
    
    // 在QImage上绘制中文文字（解决OpenCV putText不支持中文的问题）
    drawChineseTextOnImage(image);
    
    videoLabel->setPixmap(QPixmap::fromImage(image));
}

cv::Mat MainWindow::processFrame(const cv::Mat& frame)
{
    cv::Mat result = frame.clone();

    if (!isDetecting) {
        return result;
    }

    cv::Mat facesMat = faceDetector.detectFacesRaw(result);

    if (facesMat.empty()) {
        unrecognizedFrameCount++;
        if (unrecognizedFrameCount >= UNRECOGNIZED_THRESHOLD) {
            currentEmployeeId = -1;
            lastConfidence = 0.0;
            checkInBtn->setEnabled(false);
            checkOutBtn->setEnabled(false);
        }
        return result;
    }

    int bestLabel = -1;
    double bestConfidence = 0.0;

    for (int r = 0; r < facesMat.rows; ++r) {
        int x = static_cast<int>(facesMat.at<float>(r, 0));
        int y = static_cast<int>(facesMat.at<float>(r, 1));
        int w = static_cast<int>(facesMat.at<float>(r, 2));
        int h = static_cast<int>(facesMat.at<float>(r, 3));
        
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        if (x + w > result.cols) w = result.cols - x;
        if (y + h > result.rows) h = result.rows - y;
        if (w <= 0 || h <= 0) continue;
        
        cv::Rect face(x, y, w, h);
        
        double confidence = 0.0;
        int label = faceRecognizer.predictFace(result, facesMat.row(r), &confidence);

        drawFaceInfo(result, face, label, confidence);

        if (label >= 0 && confidence > bestConfidence) {
            bestLabel = label;
            bestConfidence = confidence;
        }
    }

    if (bestLabel >= 0) {
        currentEmployeeId = bestLabel;
        lastConfidence = bestConfidence;
        unrecognizedFrameCount = 0;
        updateCheckButtonsState();
        
        if (QDateTime::currentDateTime().msecsTo(lastRecognizedTime) < -RECOGNITION_COOLDOWN_MS) {
            onFaceDetected(bestLabel, bestConfidence);
        }
    } else {
        unrecognizedFrameCount++;
        if (unrecognizedFrameCount >= UNRECOGNIZED_THRESHOLD) {
            currentEmployeeId = -1;
            lastConfidence = 0.0;
            checkInBtn->setEnabled(false);
            checkOutBtn->setEnabled(false);
        }
    }

    return result;
}

void MainWindow::drawFaceInfo(cv::Mat& frame, const cv::Rect& faceRect, int label, double confidence)
{
    EmployeeInfo info = faceRecognizer.getEmployeeInfo(label);

    cv::Scalar boxColor;
    bool isRecognized = (label >= 0 && info.id >= 0);

    if (isRecognized) {
        boxColor = cv::Scalar(39, 174, 96);

        FaceDisplayInfo displayInfo;
        displayInfo.faceRect = faceRect;
        displayInfo.name = info.name + " (" + std::to_string((int)confidence) + "%)";
        displayInfo.confidence = confidence;
        displayInfo.isRecognized = true;
        currentFaceInfos.push_back(displayInfo);
    } else {
        boxColor = cv::Scalar(231, 76, 60);

        FaceDisplayInfo displayInfo;
        displayInfo.faceRect = faceRect;
        displayInfo.name = "未识别";
        displayInfo.confidence = -1.0;
        displayInfo.isRecognized = false;
        currentFaceInfos.push_back(displayInfo);
    }

    rectangle(frame, faceRect, boxColor, 2);
}

void MainWindow::drawChineseTextOnImage(QImage& image)
{
    if (currentFaceInfos.empty()) return;

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);

    for (const auto& faceInfo : currentFaceInfos) {
        QFont font("Microsoft YaHei", 14, QFont::Bold);
        painter.setFont(font);

        QString text = QString::fromStdString(faceInfo.name);

        QFontMetrics fm(font);
        QRect textRect = fm.boundingRect(text);
        
        int textX = faceInfo.faceRect.x;
        int textY = faceInfo.faceRect.y - 10;
        
        if (textY - textRect.height() < 0) {
            textY = faceInfo.faceRect.y + faceInfo.faceRect.height + textRect.height() + 5;
        }

        QColor bgColor, textColor;
        if (faceInfo.isRecognized) {
            bgColor = QColor(39, 174, 96);
            textColor = QColor(255, 255, 255);
        } else {
            bgColor = QColor(231, 76, 60);
            textColor = QColor(255, 255, 255);
        }

        QRect bgRect(textX - 2, textY - textRect.height() - 5,
                     textRect.width() + 4, textRect.height() + 10);
        painter.fillRect(bgRect, bgColor);

        painter.setPen(textColor);
        painter.drawText(bgRect, Qt::AlignCenter, text);
    }

    painter.end();
}

QImage MainWindow::cvMatToQImage(const cv::Mat& mat)
{
    if (mat.empty()) {
        return QImage();
    }

    cv::Mat tempMat;
    
    // 统一转换为 RGB 格式（最可靠的方法）
    if (mat.channels() == 3) {
        // BGR -> RGB（OpenCV 默认是 BGR）
        if (mat.type() == CV_8UC3) {
            cvtColor(mat, tempMat, cv::COLOR_BGR2RGB);
        } else {
            // 其他 3 通道格式也尝试转换
            cvtColor(mat, tempMat, cv::COLOR_BGR2RGB);
        }
    } else if (mat.channels() == 4) {
        // BGRA -> RGBA
        cvtColor(mat, tempMat, cv::COLOR_BGRA2RGBA);
    } else if (mat.channels() == 1) {
        // 灰度图 -> RGB（扩展为3通道）
        cvtColor(mat, tempMat, cv::COLOR_GRAY2RGB);
    } else {
        // 未知格式，尝试直接复制
        qWarning() << "Unknown format, channels:" << mat.channels();
        tempMat = mat.clone();
        
        // 如果是单通道，转成 RGB
        if (tempMat.channels() == 1) {
            cvtColor(tempMat, tempMat, cv::COLOR_GRAY2RGB);
        }
    }

    // 创建 QImage（确保数据连续）
    if (!tempMat.isContinuous()) {
        tempMat = tempMat.clone(); // 确保内存连续
    }

    QImage image(tempMat.data, 
                tempMat.cols, 
                tempMat.rows, 
                static_cast<int>(tempMat.step), 
                QImage::Format_RGB888);
    
    return image.copy(); // 深拷贝，避免悬空指针
}

void MainWindow::onFaceDetected(int employeeId, double confidence)
{
    EmployeeInfo info = faceRecognizer.getEmployeeInfo(employeeId);
    
    updateStatusMessage(QString("检测到: %1 (%2%)\n部门: %3")
                       .arg(QString::fromStdString(info.name))
                       .arg((int)confidence)
                       .arg(QString::fromStdString(info.department)));

    lastRecognizedTime = QDateTime::currentDateTime();

    if (currentCheckMode == CheckMode::Auto) {
        autoCheckInTimer->start(3000);
        qDebug() << "[AUTO-MODE] Will auto check-in/out in 3 seconds...";
    }
}

void MainWindow::autoCheckIn()
{
    if (currentEmployeeId < 0 || !isCameraOpen) {
        return;
    }

    checkInAttendance();
}

void MainWindow::checkInAttendance()
{
    if (currentEmployeeId < 0) {
        QMessageBox::warning(this, "警告", 
            "未检测到已注册的人脸信息！\n\n"
            "请确保：\n"
            "1. 人脸在摄像头范围内并正对镜头\n"
            "2. 已完成人员注册");
        qDebug() << "[CHECK-IN] ❌ 签到失败：未检测到已注册人脸";
        return;
    }

    EmployeeInfo info = faceRecognizer.getEmployeeInfo(currentEmployeeId);

    bool hasUnrecognized = false;
    int unrecognizedCount = 0;
    for (const auto& faceInfo : currentFaceInfos) {
        if (!faceInfo.isRecognized) {
            hasUnrecognized = true;
            unrecognizedCount++;
        }
    }
    
    if (hasUnrecognized) {
        qDebug() << "[CHECK-IN] ⚠️ 签到时检测到" << unrecognizedCount << "名未识别人员"
                 << "- 已识别人员:" << QString::fromStdString(info.name) << "继续签到";
        
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "检测到未识别人员",
            QString("检测到已注册人员：%1（相似度：%2%）\n\n"
                    "同时检测到 %3 名未识别人员在场。\n\n"
                    "⚠️ 未识别人员不会影响您的签到。\n\n"
                    "是否继续签到？")
                .arg(QString::fromStdString(info.name))
                .arg((int)lastConfidence)
                .arg(unrecognizedCount),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::Yes
        );
        
        if (reply == QMessageBox::No) {
            return;
        }
    }

    bool success = DatabaseManager::instance().checkIn(currentEmployeeId);
    
    if (success) {
        QString message = QString(
            "✅ 打卡成功！\n\n"
            "姓名：%1\n"
            "工号：%2\n"
            "部门：%3\n"
            "时间：%4"
        ).arg(QString::fromStdString(info.name))
         .arg(currentEmployeeId)
         .arg(QString::fromStdString(info.department))
         .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));

        QMessageBox::information(this, "签到成功", message);
        updateStatusMessage(QString("%1 签到成功！").arg(QString::fromStdString(info.name)));
        
        qDebug() << "[CHECK-IN] ✅ 签到成功:" << QString::fromStdString(info.name)
                 << "ID:" << currentEmployeeId
                 << "相似度:" << lastConfidence << "%"
                 << (hasUnrecognized ? "(有未识别人员在场)" : "");
        
        updateRecentRecords();
        
        currentEmployeeId = -1;
        unrecognizedFrameCount = 0;
        lastRecognizedTime = QDateTime::currentDateTime().addSecs(-RECOGNITION_COOLDOWN_MS/1000-10);
        
        updateCheckButtonsState();
    } else {
        EmployeeInfo empInfo = faceRecognizer.getEmployeeInfo(currentEmployeeId);
        QMessageBox::warning(this, "签到失败", 
            QString("%1 今天已经打过卡了！\n\n每人每天只能签到一次。").arg(QString::fromStdString(empInfo.name)));
        qDebug() << "[CHECK-IN] ❌ 重复签到:" << QString::fromStdString(empInfo.name);
    }
}

void MainWindow::checkOutAttendance()
{
    if (currentEmployeeId < 0) {
        QMessageBox::warning(this, "警告", 
            "未检测到已注册的人脸信息！\n\n"
            "请确保：\n"
            "1. 人脸在摄像头范围内并正对镜头\n"
            "2. 已完成人员注册");
        qDebug() << "[CHECK-OUT] ❌ 签退失败：未检测到已注册人脸";
        return;
    }

    EmployeeInfo info = faceRecognizer.getEmployeeInfo(currentEmployeeId);

    bool hasUnrecognized = false;
    int unrecognizedCount = 0;
    for (const auto& faceInfo : currentFaceInfos) {
        if (!faceInfo.isRecognized) {
            hasUnrecognized = true;
            unrecognizedCount++;
        }
    }
    
    if (hasUnrecognized) {
        qDebug() << "[CHECK-OUT] ⚠️ 签退时检测到" << unrecognizedCount << "名未识别人员"
                 << "- 已识别人员:" << QString::fromStdString(info.name) << "继续签退";
        
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "检测到未识别人员",
            QString("检测到已注册人员：%1（相似度：%2%）\n\n"
                    "同时检测到 %3 名未识别人员在场。\n\n"
                    "⚠️ 未识别人员不会影响您的签退。\n\n"
                    "是否继续签退？")
                .arg(QString::fromStdString(info.name))
                .arg((int)lastConfidence)
                .arg(unrecognizedCount),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::Yes
        );
        
        if (reply == QMessageBox::No) {
            return;
        }
    }

    bool success = DatabaseManager::instance().checkOut(currentEmployeeId);
    
    if (success) {
        QString message = QString(
            "🚪 签退成功！\n\n"
            "姓名：%1\n"
            "工号：%2\n"
            "部门：%3\n"
            "签退时间：%4\n\n"
            "辛苦了，祝您回家愉快！"
        ).arg(QString::fromStdString(info.name))
         .arg(currentEmployeeId)
         .arg(QString::fromStdString(info.department))
         .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));

        QMessageBox::information(this, "签退成功", message);
        updateStatusMessage(QString("%1 签退成功！下班愉快！").arg(QString::fromStdString(info.name)));
        
        qDebug() << "[CHECK-OUT] ✅ 签退成功:" << QString::fromStdString(info.name)
                 << "ID:" << currentEmployeeId
                 << (hasUnrecognized ? "(有未识别人员在场)" : "");
        
        updateRecentRecords();
        
        currentEmployeeId = -1;
        unrecognizedFrameCount = 0;
        lastRecognizedTime = QDateTime::currentDateTime().addSecs(-RECOGNITION_COOLDOWN_MS/1000-10);
        
        updateCheckButtonsState();
    } else {
        EmployeeInfo empInfo = faceRecognizer.getEmployeeInfo(currentEmployeeId);
        QMessageBox::warning(this, "签退失败", 
            QString("%1 签退失败！\n\n可能原因：\n• 今天还没有签到记录\n• 今天已经签退过了").arg(QString::fromStdString(empInfo.name)));
        qDebug() << "[CHECK-OUT] ❌ 签退失败:" << QString::fromStdString(empInfo.name);
    }
}

void MainWindow::updateCheckButtonsState()
{
    // 查询当前员工今天的签到/签退状态
    if (currentEmployeeId < 0) {
        checkInBtn->setEnabled(false);
        checkOutBtn->setEnabled(false);
        return;
    }

    // 使用简化的判断逻辑：只检查是否有今天的签到记录
    auto records = DatabaseManager::instance().getAttendanceByDate(QDate::currentDate());
    bool hasCheckedInToday = false;

    for (const auto& record : records) {
        if (record.employeeId == currentEmployeeId) {
            hasCheckedInToday = true;
            break; // 找到该员工今天的记录就停止
        }
    }

    // 根据状态启用/禁用按钮
    if (!hasCheckedInToday) {
        // 还没签到 → 只能签到
        checkInBtn->setEnabled(true);
        checkOutBtn->setEnabled(false);
        checkInBtn->setText("✅ 签到打卡");
        checkOutBtn->setText("🚪 签退下班（需先签到）");
    } else {
        // 已签到 → 允许签退（checkOut函数内部会判断是否重复）
        checkInBtn->setEnabled(false);
        checkOutBtn->setEnabled(true);
        checkInBtn->setText("✅ 已签到");
        checkOutBtn->setText("🚪 签退下班");
        
        // 注意：实际的签退重复检测由 DatabaseManager::checkOut() 负责
        // 如果用户点击签退时已经签退过，checkOut() 会返回 false 并显示提示
    }
}

// ==================== 模式切换功能实现 ====================

void MainWindow::setManualMode()
{
    currentCheckMode = CheckMode::Manual;
    
    // 更新菜单选中状态
    manualModeAction->setChecked(true);
    
    // 更新模式显示
    updateModeDisplay();
    
    // 更新状态消息
    updateStatusMessage("已切换到【手动模式】 - 请手动点击按钮完成签到/签退");
    
    qDebug() << "[MODE] Switched to MANUAL mode";
}

void MainWindow::setAutoMode()
{
    // 显示警告确认对话框
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, 
        "模式切换确认",
        "确定要切换到【自动模式】吗？\n\n"
        "⚠️ 警告：\n"
        "• 检测到人脸后将在3秒内自动执行签到/签退\n"
        "• 可能会导致误操作（如路人经过被误签到）\n"
        "• 建议仅在受控环境中使用此模式\n\n"
        "是否确认切换？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    
    if (reply == QMessageBox::No) {
        // 用户取消，保持手动模式
        manualModeAction->setChecked(true);
        return;
    }
    
    currentCheckMode = CheckMode::Auto;
    
    // 更新菜单选中状态
    autoModeAction->setChecked(true);
    
    // 更新模式显示
    updateModeDisplay();
    
    // 更新状态消息
    updateStatusMessage("已切换到【自动模式】 - 检测到人脸后3秒自动执行");
    
    qDebug() << "[MODE] Switched to AUTO mode (3s delay)";
}

void MainWindow::initializeModeUI()
{
    // 创建模式状态标签（在状态栏中显示）
    modeStatusLabel = new QLabel(this);
    modeStatusLabel->setMinimumWidth(150);
    modeStatusLabel->setAlignment(Qt::AlignCenter);
    modeStatusLabel->setStyleSheet(
        "QLabel {"
        "   background-color: #27ae60;"
        "   color: white;"
        "   padding: 4px 12px;"
        "   border-radius: 4px;"
        "   font-weight: bold;"
        "   font-size: 11px;"
        "}"
    );
    
    // 将标签添加到状态栏
    statusBar()->addPermanentWidget(modeStatusLabel);
    
    // 创建识别模式标签（显示当前识别引擎）
    QLabel *recognitionModeLabel = new QLabel(this);
    recognitionModeLabel->setMinimumWidth(180);
    recognitionModeLabel->setAlignment(Qt::AlignCenter);
    recognitionModeLabel->setText(recognitionModeText);  // 显示 YuNet+SFace 引擎信息
    recognitionModeLabel->setStyleSheet(
        "QLabel {"
        "   background-color: #27ae60;"  // 绿色背景（表示高精度模式）
        "   color: white;"
        "   padding: 4px 12px;"
        "   border-radius: 4px;"
        "   font-weight: bold;"
        "   font-size: 11px;"
        "}"
    );
    
    // 添加到状态栏（在打卡模式标签之后）
    statusBar()->addPermanentWidget(recognitionModeLabel);
    
    // 初始化显示为手动模式
    updateModeDisplay();
}

void MainWindow::updateModeDisplay()
{
    if (!modeStatusLabel) return;
    
    if (currentCheckMode == CheckMode::Manual) {
        modeStatusLabel->setText("🔘 手动模式");
        modeStatusLabel->setStyleSheet(
            "QLabel {"
            "   background-color: #27ae60;"  // 绿色
            "   color: white;"
            "   padding: 4px 12px;"
            "   border-radius: 4px;"
            "   font-weight: bold;"
            "   font-size: 11px;"
            "}"
        );
        
        // 更新按钮文字提示
        if (checkInBtn) checkInBtn->setToolTip("点击按钮手动签到");
        if (checkOutBtn) checkOutBtn->setToolTip("点击按钮手动签退");
        
    } else {
        modeStatusLabel->setText("⚡ 自动模式");
        modeStatusLabel->setStyleSheet(
            "QLabel {"
            "   background-color: #e74c3c;"  // 红色
            "   color: white;"
            "   padding: 4px 12px;"
            "   border-radius: 4px;"
            "   font-weight: bold;"
            "   font-size: 11px;"
            "}"
        );
        
        // 更新按钮文字提示
        if (checkInBtn) checkInBtn->setToolTip("检测到人脸后3秒自动签到");
        if (checkOutBtn) checkOutBtn->setToolTip("检测到人脸后3秒自动签退");
    }
}

void MainWindow::showEmployeeManager()
{
    EmployeeManager *manager = new EmployeeManager(this, &faceDetector, &faceRecognizer);
    manager->setAttribute(Qt::WA_DeleteOnClose);
    manager->exec();
    
    // 刷新员工列表后重新训练模型
    updateStatusMessage("员工数据已更新");
}

void MainWindow::showAttendanceWidget()
{
    AttendanceWidget *widget = new AttendanceWidget(this);
    widget->setAttribute(Qt::WA_DeleteOnClose);
    widget->setWindowFlags(Qt::Window); // 确保是独立窗口
    widget->show();
    widget->raise(); // 提升到最前面
    widget->activateWindow(); // 激活窗口
}

void MainWindow::updateStatusMessage(const QString& message)
{
    statusLabel->setText(message);
    statusBar()->showMessage(message, 5000);
}

void MainWindow::updateRecentRecords()
{
    auto records = DatabaseManager::instance().getAttendanceByDate(QDate::currentDate());
    
    recentTable->setRowCount(0); // 清空现有行
    
    for (const auto& record : records) {
        int row = recentTable->rowCount();
        recentTable->insertRow(row);
        
        recentTable->setItem(row, 0, new QTableWidgetItem(record.employeeName));
        recentTable->setItem(row, 1, new QTableWidgetItem(DatabaseManager::instance().getEmployeeById(record.employeeId).department));
        recentTable->setItem(row, 2, new QTableWidgetItem(record.checkInTime.toString("hh:mm:ss")));
        
        QTableWidgetItem *statusItem = new QTableWidgetItem(record.status);
        if (record.status == "正常") {
            statusItem->setForeground(QColor(39, 174, 96)); // 绿色
        } else if (record.status == "迟到") {
            statusItem->setForeground(QColor(231, 76, 60)); // 红色
        } else if (record.status == "早退") {
            statusItem->setForeground(QColor(243, 156, 18)); // 橙色
        }
        recentTable->setItem(row, 3, statusItem);
    }

    // 调整列宽
    recentTable->resizeColumnsToContents();
}
