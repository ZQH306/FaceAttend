#include "employeemanager.h"
#include "ui_employeemanager.h"
#include "databasemanager.h"
#include <QDir>
#include <QDebug>
#include <QDateTime>
#include <QHeaderView>
#include <QMessageBox>
#include <QCoreApplication>

EmployeeManager::EmployeeManager(QWidget *parent, FaceDetector *detector, FaceRecognizer *recognizer)
    : QDialog(parent)
    , ui(new Ui::EmployeeManager)
    , faceDetector(detector)
    , faceRecognizer(recognizer)
{
    ui->setupUi(this);
    
    setupUI();
    setupConnections();
    populateDepartments();
    refreshEmployeeList();
}

EmployeeManager::~EmployeeManager()
{
    closeTempCamera();
    delete ui;
}

void EmployeeManager::setupUI()
{
    setStyleSheet(R"(
        QDialog {
            background-color: #f5f5f5;
        }
        QLabel#cameraPreview, QLabel#capturedFace {
            border: 2px solid #3498db;
            background-color: #000;
        }
        QLineEdit, QComboBox {
            padding: 8px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 13px;
        }
        QPushButton {
            padding: 10px 20px;
            font-size: 14px;
            border-radius: 5px;
            background-color: #3498db;
            color: white;
            border: none;
        }
        QPushButton:hover {
            background-color: #2980b9;
        }
        QPushButton#registerBtn {
            background-color: #27ae60;
        }
        QPushButton#registerBtn:hover {
            background-color: #229954;
        }
        QPushButton#deleteBtn {
            background-color: #e74c3c;
        }
        QPushButton#deleteBtn:hover {
            background-color: #c0392b;
        }
        QTableWidget {
            gridline-color: #d0d0d0;
            border: 1px solid #ccc;
            border-radius: 5px;
        }
        QHeaderView::section {
            background-color: #2c3e50;
            color: white;
            padding: 8px;
            font-weight: bold;
        }
        QGroupBox {
            font-weight: bold;
            border: 2px solid #3498db;
            border-radius: 5px;
            margin-top: 10px;
            padding-top: 10px;
        }
    )");

    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    // 左侧：注册区域
    QVBoxLayout *leftLayout = new QVBoxLayout();

    // 摄像头预览组
    QGroupBox *cameraGroup = new QGroupBox("人脸采集", this);
    QVBoxLayout *cameraLayout = new QVBoxLayout(cameraGroup);

    cameraPreview = new QLabel(this);
    cameraPreview->setObjectName("cameraPreview");
    cameraPreview->setFixedSize(320, 240);
    cameraPreview->setAlignment(Qt::AlignCenter);
    cameraPreview->setText("点击\"拍照\"按钮采集人脸");
    cameraPreview->setStyleSheet("font-size: 16px; color: #999;");
    cameraLayout->addWidget(cameraPreview, 0, Qt::AlignCenter);

    captureBtn = new QPushButton("📸 拍照采集人脸", this);
    cameraLayout->addWidget(captureBtn);

    leftLayout->addWidget(cameraGroup);

    // 已拍摄的人脸显示
    QGroupBox *capturedGroup = new QGroupBox("已采集的人脸", this);
    QVBoxLayout *capturedLayout = new QVBoxLayout(capturedGroup);

    capturedFace = new QLabel(this);
    capturedFace->setObjectName("capturedFace");
    capturedFace->setFixedSize(200, 200);
    capturedFace->setAlignment(Qt::AlignCenter);
    capturedFace->setText("未采集");
    capturedFace->setStyleSheet("font-size: 14px; color: #999;");
    capturedLayout->addWidget(capturedFace, 0, Qt::AlignCenter);

    leftLayout->addWidget(capturedGroup);

    // 员工信息输入组
    QGroupBox *infoGroup = new QGroupBox("员工信息", this);
    QGridLayout *infoLayout = new QGridLayout(infoGroup);

    infoLayout->addWidget(new QLabel("工号：", this), 0, 0);
    idEdit = new QLineEdit(this);
    idEdit->setPlaceholderText("1-6位数字（如：1001）");
    idEdit->setMaxLength(6);
    idEdit->setValidator(new QIntValidator(1, 999999, this));
    infoLayout->addWidget(idEdit, 0, 1);

    infoLayout->addWidget(new QLabel("姓名：", this), 1, 0);
    nameEdit = new QLineEdit(this);
    nameEdit->setPlaceholderText("请输入员工姓名");
    infoLayout->addWidget(nameEdit, 1, 1);

    infoLayout->addWidget(new QLabel("部门：", this), 2, 0);
    departmentCombo = new QComboBox(this);
    departmentCombo->setEditable(true);
    departmentCombo->setCurrentText("选择或输入部门");
    infoLayout->addWidget(departmentCombo, 2, 1);

    registerBtn = new QPushButton("✅ 注册员工", this);
    registerBtn->setObjectName("registerBtn");
    registerBtn->setEnabled(false);
    infoLayout->addWidget(registerBtn, 3, 0, 1, 2);

    leftLayout->addWidget(infoGroup);

    mainLayout->addLayout(leftLayout, 4);

    // 右侧：员工列表区域
    QVBoxLayout *rightLayout = new QVBoxLayout();

    QGroupBox *listGroup = new QGroupBox("员工列表", this);
    QVBoxLayout *listLayout = new QVBoxLayout(listGroup);

    employeeTable = new QTableWidget(this);
    employeeTable->setColumnCount(5);
    employeeTable->setHorizontalHeaderLabels({"工号", "姓名", "部门", "注册时间", "操作"});
    employeeTable->horizontalHeader()->setStretchLastSection(true);
    employeeTable->verticalHeader()->setVisible(false);
    employeeTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    employeeTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    employeeTable->setAlternatingRowColors(true);
    listLayout->addWidget(employeeTable);

    // 按钮行
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    refreshBtn = new QPushButton("🔄 刷新列表", this);
    buttonLayout->addWidget(refreshBtn);

    deleteBtn = new QPushButton("🗑 删除选中", this);
    deleteBtn->setObjectName("deleteBtn");
    deleteBtn->setEnabled(false);
    buttonLayout->addWidget(deleteBtn);

    listLayout->addLayout(buttonLayout);

    rightLayout->addWidget(listGroup);

    mainLayout->addLayout(rightLayout, 6);

    setLayout(mainLayout);

    // 初始化摄像头定时器
    cameraTimer = new QTimer(this);
    connect(cameraTimer, &QTimer::timeout, this, &EmployeeManager::updateCameraFrame);
}

void EmployeeManager::setupConnections()
{
    connect(captureBtn, &QPushButton::clicked, this, &EmployeeManager::captureFace);
    connect(registerBtn, &QPushButton::clicked, this, &EmployeeManager::registerEmployee);
    connect(deleteBtn, &QPushButton::clicked, this, &EmployeeManager::deleteSelectedEmployee);
    connect(refreshBtn, &QPushButton::clicked, this, &EmployeeManager::refreshEmployeeList);
    connect(employeeTable, &QTableWidget::itemSelectionChanged, this, &EmployeeManager::onTableSelectionChanged);
}

void EmployeeManager::populateDepartments()
{
    QStringList departments = {
        "技术部",
        "产品部",
        "市场部",
        "人事部",
        "财务部",
        "运营部",
        "客服部",
        "管理层"
    };
    
    for (const auto& dept : departments) {
        departmentCombo->addItem(dept);
    }
}

void EmployeeManager::openTempCamera()
{
    if (isCameraOpenForCapture) return;

    tempCamera.open(0);
    if (!tempCamera.isOpened()) {
        QMessageBox::warning(this, "错误", "无法打开摄像头！");
        return;
    }

    isCameraOpenForCapture = true;
    captureBtn->setText("⏹ 停止预览");
    cameraTimer->start(33); // ~30 FPS
}

void EmployeeManager::closeTempCamera()
{
    if (!isCameraOpenForCapture) return;

    cameraTimer->stop();
    tempCamera.release();
    isCameraOpenForCapture = false;
    captureBtn->setText("📸 拍照采集人脸");
}

void EmployeeManager::captureFace()
{
    if (!isCameraOpenForCapture) {
        openTempCamera();
        return;
    }

    // 拍照
    cv::Mat frame;
    tempCamera.read(frame);

    if (frame.empty()) {
        QMessageBox::warning(this, "警告", "无法捕获画面！");
        return;
    }

    // 使用 YuNet 检测人脸（获取原始检测行，包含关键点）
    cv::Mat facesMat = faceDetector->detectFacesRaw(frame);
    
    if (facesMat.empty()) {
        QMessageBox::warning(this, "警告", "未检测到人脸！\n\n请确保：\n1. 正对摄像头\n2. 光线充足\n3. 脸部清晰可见");
        return;
    }

    // 找到最大人脸（第一列面积最大）
    int bestRow = 0;
    float maxArea = 0;
    for (int r = 0; r < facesMat.rows; ++r) {
        float w = facesMat.at<float>(r, 2);
        float h = facesMat.at<float>(r, 3);
        float area = w * h;
        if (area > maxArea) {
            maxArea = area;
            bestRow = r;
        }
    }
    
    // 保存原始帧和检测行（用于注册时提取特征）
    capturedOriginalFrame = frame.clone();
    capturedFaceRow = facesMat.row(bestRow).clone();
    
    // 同时裁剪人脸用于UI显示
    int x = static_cast<int>(facesMat.at<float>(bestRow, 0));
    int y = static_cast<int>(facesMat.at<float>(bestRow, 1));
    int w = static_cast<int>(facesMat.at<float>(bestRow, 2));
    int h = static_cast<int>(facesMat.at<float>(bestRow, 3));
    
    int margin = static_cast<int>(w * 0.3);
    int mx = std::max(0, x - margin);
    int my = std::max(0, y - margin);
    int mw = std::min(frame.cols - mx, w + margin * 2);
    int mh = std::min(frame.rows - my, h + margin * 2);
    
    capturedImage = frame(cv::Rect(mx, my, mw, mh)).clone();
    
    // 显示捕获的人脸
    QImage faceImage = cvMatToQImage(capturedImage);
    capturedFace->setPixmap(QPixmap::fromImage(faceImage).scaled(
        capturedFace->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    
    // 启用注册按钮
    registerBtn->setEnabled(true);

    qDebug() << "人脸采集成功！请填写员工信息后点击注册。";

    // 关闭临时摄像头
    closeTempCamera();
}

void EmployeeManager::registerEmployee()
{
    if (capturedImage.empty()) {
        QMessageBox::warning(this, "警告", "请先采集人脸照片！");
        return;
    }

    if (!validateInput()) {
        return;
    }

    int empId = idEdit->text().trimmed().toInt();
    QString name = nameEdit->text().trimmed();
    QString department = departmentCombo->currentText().trimmed();

    QDir dir(QCoreApplication::applicationDirPath());
    while (!dir.isRoot()) {
        if (dir.exists("models")) {
            break;
        }
        dir.cdUp();
    }
    QString projectRoot = dir.absolutePath();
    QString facesDir = projectRoot + "/faces";
    QDir().mkpath(facesDir);
    
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString faceImagePath = QString("%1/%2_%3.jpg").arg(facesDir).arg(name).arg(timestamp);
    
    qDebug() << "[PATH] Saving face image to:" << faceImagePath;
    
    bool saveSuccess = imwrite(faceImagePath.toStdString(), capturedImage);
    if (!saveSuccess) {
        QMessageBox::critical(this, "错误", "保存人脸图片失败！");
        return;
    }

    bool dbSuccess = DatabaseManager::instance().addEmployee(empId, name, department, faceImagePath);
    if (!dbSuccess) {
        QMessageBox::critical(this, "错误", "添加员工到数据库失败！\n\n可能原因：工号已被占用");
        QFile(faceImagePath).remove();
        return;
    }

    faceRecognizer->addEmployee(empId, name.toStdString(), department.toStdString());

    if (!capturedOriginalFrame.empty() && !capturedFaceRow.empty()) {
        faceRecognizer->trainModelWithFrame(empId, capturedOriginalFrame, capturedFaceRow);
    } else {
        auto allEmployees = DatabaseManager::instance().getAllEmployees();
        std::vector<cv::Mat> trainingImages;
        std::vector<int> trainingLabels;

        for (const auto& emp : allEmployees) {
            cv::Mat faceImg = cv::imread(emp.faceImagePath.toStdString());
            if (!faceImg.empty()) {
                trainingImages.push_back(faceImg);
                trainingLabels.push_back(emp.id);
            }
        }

        if (!trainingImages.empty()) {
            faceRecognizer->trainModel(trainingImages, trainingLabels);
        }
    }

    QMessageBox::information(this, "注册成功",
        QString("员工注册成功！\n\n"
                "工号：%1\n"
                "姓名：%2\n"
                "部门：%3\n\n"
                "该员工现在可以使用人脸打卡了。")
        .arg(empId)
        .arg(name)
        .arg(department));

    idEdit->clear();
    nameEdit->clear();
    departmentCombo->setCurrentIndex(0);
    capturedFace->clear();
    capturedFace->setText("未采集");
    capturedFace->setStyleSheet("font-size: 14px; color: #999;");
    capturedImage.release();
    registerBtn->setEnabled(false);

    refreshEmployeeList();
}

void EmployeeManager::deleteSelectedEmployee()
{
    int selectedRow = employeeTable->currentRow();
    if (selectedRow < 0) {
        QMessageBox::warning(this, "警告", "请先选择要删除的员工！");
        return;
    }

    int employeeId = employeeTable->item(selectedRow, 0)->text().toInt();
    QString employeeName = employeeTable->item(selectedRow, 1)->text();

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "确认删除",
        QString("确定要删除员工 %1 吗？\n\n此操作不可恢复，且会删除其考勤记录。").arg(employeeName),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        EmployeeRecord empRecord = DatabaseManager::instance().getEmployeeById(employeeId);
        QString faceImagePath = empRecord.faceImagePath;

        bool success = DatabaseManager::instance().deleteEmployee(employeeId);
        
        if (success) {
            if (!faceImagePath.isEmpty() && QFile::exists(faceImagePath)) {
                if (QFile::remove(faceImagePath)) {
                    qDebug() << "[DELETE] 已删除人脸照片:" << faceImagePath;
                } else {
                    qDebug() << "[DELETE] ⚠️ 删除人脸照片失败:" << faceImagePath;
                }
            }
            
            refreshEmployeeList();
            
            // 重新训练模型（简化处理：直接从数据库重新加载所有数据）
            auto allEmployees = DatabaseManager::instance().getAllEmployees();
            std::vector<cv::Mat> trainingImages;
            std::vector<int> trainingLabels;

            for (const auto& emp : allEmployees) {
                cv::Mat faceImg = cv::imread(emp.faceImagePath.toStdString());
                if (!faceImg.empty()) {
                    trainingImages.push_back(faceImg);
                    trainingLabels.push_back(emp.id);
                }
            }

            if (!trainingImages.empty()) {
                faceRecognizer->clearEmployees();
                for (const auto& emp : allEmployees) {
                    faceRecognizer->addEmployee(emp.id, emp.name.toStdString(), emp.department.toStdString());
                }
                faceRecognizer->trainModel(trainingImages, trainingLabels);
                QDir delDir(QCoreApplication::applicationDirPath());
                while (!delDir.isRoot()) {
                    if (delDir.exists("models")) break;
                    delDir.cdUp();
                }
                QString delModelPath = delDir.absolutePath() + "/face_model.yml";
                faceRecognizer->saveModel(delModelPath.toStdString());
            } else {
                faceRecognizer->clearEmployees();
                // 如果没有员工了，可以删除模型文件或保留空模型
            }

            QMessageBox::information(this, "成功", QString("员工 %1 已成功删除。").arg(employeeName));
        } else {
            QMessageBox::critical(this, "错误", "删除失败！请重试。");
        }
    }
}

void EmployeeManager::refreshEmployeeList()
{
    auto employees = DatabaseManager::instance().getAllEmployees();
    
    employeeTable->setRowCount(0); // 清空现有行
    
    for (const auto& emp : employees) {
        int row = employeeTable->rowCount();
        employeeTable->insertRow(row);
        
        employeeTable->setItem(row, 0, new QTableWidgetItem(QString::number(emp.id)));
        employeeTable->setItem(row, 1, new QTableWidgetItem(emp.name));
        employeeTable->setItem(row, 2, new QTableWidgetItem(emp.department));
        employeeTable->setItem(row, 3, new QTableWidgetItem(emp.registerTime.toString("yyyy-MM-dd hh:mm")));
        
        QTableWidgetItem *actionItem = new QTableWidgetItem("查看详情");
        actionItem->setForeground(QColor(52, 152, 219));
        actionItem->setTextAlignment(Qt::AlignCenter);
        employeeTable->setItem(row, 4, actionItem);
    }

    employeeTable->resizeColumnsToContents();
    
    // 更新状态栏
    qDebug() << "共" << employees.size() << "名员工";
    this->setWindowTitle(QString("人员管理 - 共 %1 名员工").arg(employees.size()));
}

void EmployeeManager::onTableSelectionChanged()
{
    bool hasSelection = employeeTable->currentRow() >= 0;
    deleteBtn->setEnabled(hasSelection);
}

void EmployeeManager::updateCameraFrame()
{
    if (!isCameraOpenForCapture || !tempCamera.isOpened()) {
        return;
    }

    cv::Mat frame;
    tempCamera.read(frame);

    if (frame.empty()) {
        return;
    }

    // 在预览画面上绘制人脸检测框
    std::vector<cv::Rect> faces = faceDetector->detectFaces(frame);
    for (const auto& face : faces) {
        rectangle(frame, face, cv::Scalar(0, 255, 0), 2);
    }

    QImage image = cvMatToQImage(frame);
    cameraPreview->setPixmap(QPixmap::fromImage(image).scaled(
        cameraPreview->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
}

bool EmployeeManager::validateInput()
{
    QString idText = idEdit->text().trimmed();
    if (idText.isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入工号！");
        idEdit->setFocus();
        return false;
    }

    bool ok = false;
    int empId = idText.toInt(&ok);
    if (!ok || empId <= 0) {
        QMessageBox::warning(this, "验证失败", "工号必须为1-999999之间的正整数！");
        idEdit->setFocus();
        idEdit->selectAll();
        return false;
    }

    auto employees = DatabaseManager::instance().getAllEmployees();
    for (const auto& emp : employees) {
        if (emp.id == empId) {
            QMessageBox::warning(this, "验证失败",
                QString("工号 %1 已被员工 \"%2\" 使用！\n\n请使用其他工号。").arg(empId).arg(emp.name));
            idEdit->setFocus();
            idEdit->selectAll();
            return false;
        }
    }

    if (nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入员工姓名！");
        nameEdit->setFocus();
        return false;
    }

    if (departmentCombo->currentText().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请选择或输入部门！");
        departmentCombo->setFocus();
        return false;
    }

    for (const auto& emp : employees) {
        if (emp.name == nameEdit->text().trimmed()) {
            QMessageBox::warning(this, "验证失败",
                QString("员工 \"%1\" 已存在！\n\n请使用不同的姓名。").arg(nameEdit->text()));
            nameEdit->setFocus();
            nameEdit->selectAll();
            return false;
        }
    }

    return true;
}

QImage EmployeeManager::cvMatToQImage(const cv::Mat& mat)
{
    if (mat.empty()) {
        return QImage();
    }

    cv::Mat tempMat;
    
    // 统一转换为 RGB 格式（最可靠的方法）
    if (mat.channels() == 3) {
        cvtColor(mat, tempMat, cv::COLOR_BGR2RGB);
    } else if (mat.channels() == 4) {
        cvtColor(mat, tempMat, cv::COLOR_BGRA2RGBA);
    } else if (mat.channels() == 1) {
        cvtColor(mat, tempMat, cv::COLOR_GRAY2RGB);
    } else {
        qWarning() << "Unknown format, channels:" << mat.channels();
        tempMat = mat.clone();
        if (tempMat.channels() == 1) {
            cvtColor(tempMat, tempMat, cv::COLOR_GRAY2RGB);
        }
    }

    // 确保数据连续
    if (!tempMat.isContinuous()) {
        tempMat = tempMat.clone();
    }

    QImage image(tempMat.data,
                tempMat.cols,
                tempMat.rows,
                static_cast<int>(tempMat.step),
                QImage::Format_RGB888);
    
    return image.copy();
}
