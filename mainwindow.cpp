#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QHeaderView>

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
    
    updateStatusMessage("系统就绪 - 请打开摄像头开始使用");
}

MainWindow::~MainWindow()
{
    closeCamera();
    delete ui;
}

bool MainWindow::initializeSystem()
{
    qDebug() << "Initializing system...";
    
    // 1. 初始化数据库
    if (!DatabaseManager::instance().initialize()) {
        qCritical() << "Failed to initialize database";
        return false;
    }
    
    // 2. 加载人脸检测器（支持多个搜索路径）
    QString cascadePath;
    
    // 搜索路径优先级：程序目录 > 当前目录 > OpenCV 默认安装路径
    QStringList searchPaths = {
        QCoreApplication::applicationDirPath() + "/haarcascade_frontalface_alt.xml",
        "haarcascade_frontalface_alt.xml",
        "/usr/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml",
        "/usr/share/opencv/haarcascades/haarcascade_frontalface_alt.xml",
        "/usr/local/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml"
    };
    
    for (const auto& path : searchPaths) {
        if (QFile::exists(path)) {
            cascadePath = path;
            qDebug() << "Found cascade file at:" << cascadePath;
            break;
        }
    }
    
    if (!faceDetector.loadCascade(cascadePath.toStdString())) {
        QMessageBox::warning(this, "警告", 
            "无法加载人脸检测级联分类器文件\n" + cascadePath + 
            "\n\n请确保 haarcascade_frontalface_alt.xml 文件存在于程序目录");
        return false;
    }
    
    // 3. 加载或初始化人脸识别模型
    QString modelPath = "face_model.yml";
    if (QFile::exists(modelPath)) {
        if (!faceRecognizer.loadModel(modelPath.toStdString())) {
            qWarning() << "Could not load existing model, starting fresh";
        } else {
            qDebug() << "Loaded existing face recognition model";
        }
    }
    
    qDebug() << "System initialized successfully";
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

    // 帮助菜单
    QMenu *helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("关于(&About)", [this]() {
        QMessageBox::about(this, "关于",
            "<h2>人脸考勤系统 v1.0</h2>"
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

    // 生成文件名
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString filename = QString("photos/capture_%1.jpg").arg(timestamp);

    // 确保目录存在
    QDir().mkpath("photos");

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

    // 处理帧（人脸检测和识别）
    cv::Mat processedFrame = processFrame(frame);

    // 转换为 QImage 并显示
    QImage image = cvMatToQImage(processedFrame);
    videoLabel->setPixmap(QPixmap::fromImage(image));
}

cv::Mat MainWindow::processFrame(const cv::Mat& frame)
{
    cv::Mat result = frame.clone();

    if (!isDetecting) {
        return result;
    }

    // 人脸检测
    std::vector<cv::Rect> faces = faceDetector.detectFaces(result);

    for (const auto& face : faces) {
        double confidence = 0.0;
        
        // 提取人脸区域
        cv::Mat faceROI = result(face);
        
        // 人脸识别
        int label = faceRecognizer.predictFace(faceROI, &confidence);

        // 绘制人脸框和信息
        drawFaceInfo(result, face, label, confidence);

        // 如果识别到有效员工且置信度足够高
        if (label >= 0 && confidence < 80.0 && 
            QDateTime::currentDateTime().msecsTo(lastRecognizedTime) < -RECOGNITION_COOLDOWN_MS) {
            
            onFaceDetected(label, confidence);
        }
    }

    return result;
}

void MainWindow::drawFaceInfo(cv::Mat& frame, const cv::Rect& faceRect, int label, double confidence)
{
    // 绘制人脸矩形框
    rectangle(frame, faceRect, cv::Scalar(52, 152, 219), 2);

    // 获取员工信息
    EmployeeInfo info = faceRecognizer.getEmployeeInfo(label);

    std::string nameText;
    cv::Scalar boxColor;

    if (label >= 0 && info.id >= 0) {
        // 已识别的员工
        nameText = info.name + " (" + std::to_string((int)(100-confidence)) + "%)";
        boxColor = cv::Scalar(39, 174, 96); // 绿色：识别成功
        
        currentEmployeeId = label;
        lastConfidence = confidence;
    } else {
        // 未识别或陌生人
        nameText = "未识别";
        boxColor = cv::Scalar(231, 76, 60); // 红色：未识别
        
        currentEmployeeId = -1;
        lastConfidence = -1.0;
    }

    // 绘制标签背景
    int baseline = 0;
    cv::Size textSize = cv::getTextSize(nameText, cv::FONT_HERSHEY_SIMPLEX, 0.7, 2, &baseline);
    
    cv::Point textOrigin(faceRect.x, faceRect.y - 10);
    if (textOrigin.y < 0) textOrigin.y = faceRect.y + faceRect.height + textSize.height + 10;

    rectangle(frame, 
              cv::Point(textOrigin.x - 2, textOrigin.y - textSize.height - 5),
              cv::Point(textOrigin.x + textSize.width + 2, textOrigin.y + baseline + 5),
              boxColor, -1);

    putText(frame, nameText, textOrigin, cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);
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
                       .arg((int)(100-confidence))
                       .arg(QString::fromStdString(info.department)));

    lastRecognizedTime = QDateTime::currentDateTime();

    // 延迟自动打卡（给用户反应时间）
    autoCheckInTimer->start(1500); // 1.5秒后自动打卡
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
        QMessageBox::warning(this, "警告", "未检测到有效的人脸信息！\n\n请确保人脸在摄像头范围内并正对镜头。");
        return;
    }

    EmployeeInfo info = faceRecognizer.getEmployeeInfo(currentEmployeeId);
    
    // 执行打卡操作
    bool success = DatabaseManager::instance().checkIn(currentEmployeeId);
    
    if (success) {
        // 显示成功消息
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

        QMessageBox::information(this, "打卡成功", message);
        updateStatusMessage(QString("%1 打卡成功！").arg(QString::fromStdString(info.name)));
        
        // 更新最近记录表格
        updateRecentRecords();
        
        // 重置识别状态，避免重复打卡
        currentEmployeeId = -1;
        lastRecognizedTime = QDateTime::currentDateTime().addSecs(-RECOGNITION_COOLDOWN_MS/1000-10);
    } else {
        EmployeeInfo empInfo = faceRecognizer.getEmployeeInfo(currentEmployeeId);
        QMessageBox::warning(this, "打卡失败", 
            QString("%1 今天已经打过卡了！\n\n每人每天只能打一次卡。").arg(QString::fromStdString(empInfo.name)));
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
    widget->show();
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
