#include "attendancewidget.h"
#include "databasemanager.h"
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QDate>
#include <QDebug>

AttendanceWidget::AttendanceWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setupConnections();
    populateEmployeeList();
    
    // 默认显示今天的记录
    onTodayClicked();
}

AttendanceWidget::~AttendanceWidget()
{
}

void AttendanceWidget::setupUI()
{
    setStyleSheet(R"(
        QWidget {
            background-color: #f5f5f5;
        }
        QGroupBox {
            font-weight: bold;
            border: 2px solid #3498db;
            border-radius: 5px;
            margin-top: 10px;
            padding-top: 10px;
            background-color: white;
        }
        QPushButton {
            padding: 8px 16px;
            font-size: 13px;
            border-radius: 4px;
            background-color: #3498db;
            color: white;
            border: none;
        }
        QPushButton:hover {
            background-color: #2980b9;
        }
        QPushButton#todayBtn, QPushButton#weekBtn, QPushButton#monthBtn {
            background-color: #9b59b6;
        }
        QPushButton#todayBtn:hover, QPushButton#weekBtn:hover, QPushButton#monthBtn:hover {
            background-color: #8e44ad;
        }
        QPushButton#exportBtn {
            background-color: #27ae60;
        }
        QPushButton#exportBtn:hover {
            background-color: #229954;
        }
        QComboBox, QDateEdit {
            padding: 6px;
            border: 1px solid #ccc;
            border-radius: 4px;
        }
        QTableWidget {
            gridline-color: #e0e0e0;
            border: 1px solid #ccc;
            border-radius: 5px;
            background-color: white;
        }
        QHeaderView::section {
            background-color: #2c3e50;
            color: white;
            padding: 8px;
            font-weight: bold;
            border: none;
        }
        QLabel[style="stat-label"] {
            font-size: 16px;
            font-weight: bold;
            color: #2c3e50;
        }
        QLabel[style="stat-value"] {
            font-size: 24px;
            font-weight: bold;
            color: #27ae60;
        }
        QTextEdit {
            border: 1px solid #ccc;
            border-radius: 4px;
            background-color: #fafafa;
        }
    )");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // ===== 查询条件区域 =====
    QGroupBox *queryGroup = new QGroupBox("查询条件", this);
    QHBoxLayout *queryLayout = new QHBoxLayout(queryGroup);

    queryLayout->addWidget(new QLabel("员工：", this));
    employeeCombo = new QComboBox(this);
    employeeCombo->setMinimumWidth(150);
    employeeCombo->addItem("全部员工");
    queryLayout->addWidget(employeeCombo);

    queryLayout->addWidget(new QLabel("开始日期：", this));
    startDateEdit = new QDateEdit(QDate::currentDate(), this);
    startDateEdit->setCalendarPopup(true);
    startDateEdit->setDisplayFormat("yyyy-MM-dd");
    queryLayout->addWidget(startDateEdit);

    queryLayout->addWidget(new QLabel("结束日期：", this));
    endDateEdit = new QDateEdit(QDate::currentDate(), this);
    endDateEdit->setCalendarPopup(true);
    endDateEdit->setDisplayFormat("yyyy-MM-dd");
    queryLayout->addWidget(endDateEdit);

    queryBtn = new QPushButton("🔍 查询", this);
    queryLayout->addWidget(queryBtn);

    // 快捷按钮
    todayBtn = new QPushButton("今天", this);
    todayBtn->setObjectName("todayBtn");
    queryLayout->addWidget(todayBtn);

    weekBtn = new QPushButton("本周", this);
    weekBtn->setObjectName("weekBtn");
    queryLayout->addWidget(weekBtn);

    monthBtn = new QPushButton("本月", this);
    monthBtn->setObjectName("monthBtn");
    queryLayout->addWidget(monthBtn);

    exportBtn = new QPushButton("📥 导出CSV", this);
    exportBtn->setObjectName("exportBtn");
    queryLayout->addWidget(exportBtn);

    mainLayout->addWidget(queryGroup);

    // ===== 统计信息区域 =====
    QGroupBox *statsGroup = new QGroupBox("统计概览", this);
    QHBoxLayout *statsLayout = new QHBoxLayout(statsGroup);

    // 总员工数
    QVBoxLayout *empStatsLayout = new QVBoxLayout();
    totalEmployeesLabel = new QLabel("总员工数：0", this);
    totalEmployeesLabel->setStyleSheet("font-size: 14px; color: #555;");
    empStatsLayout->addWidget(totalEmployeesLabel);

    todayAttendanceLabel = new QLabel("今日出勤：0 人", this);
    todayAttendanceLabel->setProperty("style", "stat-value");
    empStatsLayout->addWidget(todayAttendanceLabel);

    statsLayout->addLayout(empStatsLayout);

    statsLayout->addSpacing(20);

    // 出勤率
    QVBoxLayout *rateLayout = new QVBoxLayout();
    attendanceRateLabel = new QLabel("出勤率：--", this);
    attendanceRateLabel->setProperty("style", "stat-label");
    rateLayout->addWidget(attendanceRateLabel);

    attendanceRateBar = new QProgressBar(this);
    attendanceRateBar->setRange(0, 100);
    attendanceRateBar->setValue(0);
    attendanceRateBar->setTextVisible(true);
    attendanceRateBar->setFormat("%p%");
    attendanceRateBar->setFixedHeight(25);
    rateLayout->addWidget(attendanceRateBar);

    statsLayout->addLayout(rateLayout);

    statsLayout->addSpacing(20);

    // 部门统计
    QVBoxLayout *deptStatsLayout = new QVBoxLayout();
    deptStatsLayout->addWidget(new QLabel("部门出勤情况：", this));

    departmentStatsText = new QTextEdit(this);
    departmentStatsText->setReadOnly(true);
    departmentStatsText->setMaximumHeight(80);
    deptStatsLayout->addWidget(departmentStatsText);

    statsLayout->addLayout(deptStatsLayout);

    mainLayout->addWidget(statsGroup);

    // ===== 考勤记录表格区域 =====
    QGroupBox *recordsGroup = new QGroupBox("考勤记录详情", this);
    QVBoxLayout *recordsLayout = new QVBoxLayout(recordsGroup);

    recordsTable = new QTableWidget(this);
    recordsTable->setColumnCount(7);
    recordsTable->setHorizontalHeaderLabels({
        "序号",
        "工号",
        "姓名",
        "部门",
        "签到时间",
        "签退时间",
        "状态"
    });
    recordsTable->horizontalHeader()->setStretchLastSection(true);
    recordsTable->verticalHeader()->setVisible(false);
    recordsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recordsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    recordsTable->setAlternatingRowColors(true);
    recordsTable->setSortingEnabled(true);
    recordsLayout->addWidget(recordsTable);

    mainLayout->addWidget(recordsGroup);

    setLayout(mainLayout);
}

void AttendanceWidget::setupConnections()
{
    connect(queryBtn, &QPushButton::clicked, this, &AttendanceWidget::onDateRangeQuery);
    connect(todayBtn, &QPushButton::clicked, this, &AttendanceWidget::onTodayClicked);
    connect(weekBtn, &QPushButton::clicked, this, &AttendanceWidget::onThisWeekClicked);
    connect(monthBtn, &QPushButton::clicked, this, &AttendanceWidget::onThisMonthClicked);
    connect(exportBtn, &QPushButton::clicked, this, &AttendanceWidget::exportToCSV);
    connect(employeeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &AttendanceWidget::onEmployeeSelected);
}

void AttendanceWidget::populateEmployeeList()
{
    auto employees = DatabaseManager::instance().getAllEmployees();
    
    employeeCombo->clear();
    employeeCombo->addItem("全部员工", -1); // -1 表示查询所有
    
    for (const auto& emp : employees) {
        employeeCombo->addItem(QString("%1 (ID:%2)").arg(emp.name).arg(emp.id), emp.id);
    }
}

void AttendanceWidget::onTodayClicked()
{
    QDate today = QDate::currentDate();
    startDateEdit->setDate(today);
    endDateEdit->setDate(today);
    
    loadRecords(today, today);
    refreshStats();
}

void AttendanceWidget::onThisWeekClicked()
{
    QDate today = QDate::currentDate();
    int dayOfWeek = today.dayOfWeek(); // 1=周一, 7=周日
    QDate monday = today.addDays(-(dayOfWeek - 1)); // 本周一
    
    startDateEdit->setDate(monday);
    endDateEdit->setDate(today);
    
    loadRecords(monday, today);
    refreshStats();
}

void AttendanceWidget::onThisMonthClicked()
{
    QDate today = QDate::currentDate();
    QDate firstDayOfMonth(today.year(), today.month(), 1);
    
    startDateEdit->setDate(firstDayOfMonth);
    endDateEdit->setDate(today);
    
    loadRecords(firstDayOfMonth, today);
    refreshStats();
}

void AttendanceWidget::onDateRangeQuery()
{
    QDate start = startDateEdit->date();
    QDate end = endDateEdit->date();

    if (start > end) {
        QMessageBox::warning(this, "错误", "开始日期不能晚于结束日期！");
        return;
    }

    loadRecords(start, end);
    refreshStats();
}

void AttendanceWidget::onEmployeeSelected()
{
    onDateRangeQuery(); // 员工选择变化时重新查询
}

void AttendanceWidget::loadRecords(const QDate& startDate, const QDate& endDate, int employeeId)
{
    if (employeeId == -1) {
        // 从 combo box 获取选中的员工 ID
        employeeId = employeeCombo->currentData().toInt();
    }

    std::vector<AttendanceRecord> records;

    if (employeeId > 0) {
        // 查询特定员工的记录
        records = DatabaseManager::instance().getAttendanceByEmployee(employeeId, startDate, endDate);
    } else {
        // 查询所有员工的记录
        records = DatabaseManager::instance().getAttendanceByDateRange(startDate, endDate);
    }

    // 填充表格
    recordsTable->setRowCount(0);

    int index = 1;
    for (const auto& record : records) {
        int row = recordsTable->rowCount();
        recordsTable->insertRow(row);

        recordsTable->setItem(row, 0, new QTableWidgetItem(QString::number(index++)));
        recordsTable->setItem(row, 1, new QTableWidgetItem(QString::number(record.employeeId)));
        
        QTableWidgetItem *nameItem = new QTableWidgetItem(record.employeeName);
        nameItem->setTextAlignment(Qt::AlignCenter);
        recordsTable->setItem(row, 2, nameItem);

        EmployeeRecord emp = DatabaseManager::instance().getEmployeeById(record.employeeId);
        QTableWidgetItem *deptItem = new QTableWidgetItem(emp.department);
        deptItem->setTextAlignment(Qt::AlignCenter);
        recordsTable->setItem(row, 3, deptItem);

        QTableWidgetItem *checkInItem = new QTableWidgetItem(record.checkInTime.toString("MM-dd hh:mm:ss"));
        checkInItem->setTextAlignment(Qt::AlignCenter);
        recordsTable->setItem(row, 4, checkInItem);

        QTableWidgetItem *checkOutItem = new QTableWidgetItem("--");
        checkOutItem->setTextAlignment(Qt::AlignCenter);
        recordsTable->setItem(row, 5, checkOutItem);

        QTableWidgetItem *statusItem = new QTableWidgetItem(record.status);
        statusItem->setTextAlignment(Qt::AlignCenter);
        
        // 根据状态设置颜色
        if (record.status == "正常") {
            statusItem->setBackground(QColor(209, 236, 241)); // 浅蓝
            statusItem->setForeground(QColor(39, 174, 96)); // 绿色文字
        } else if (record.status == "迟到") {
            statusItem->setBackground(QColor(253, 237, 236)); // 浅红
            statusItem->setForeground(QColor(192, 57, 43)); // 红色文字
        } else if (record.status == "早退") {
            statusItem->setBackground(QColor(254, 249, 231)); // 浅黄
            statusItem->setForeground(QColor(243, 156, 18)); // 橙色文字
        }
        
        recordsTable->setItem(row, 6, statusItem);
    }

    // 调整列宽
    recordsTable->resizeColumnsToContents();

    // 更新标题显示记录数量
    QString title = QString("考勤记录详情（共 %1 条）").arg(records.size());
    dynamic_cast<QGroupBox*>(recordsTable->parent())->setTitle(title);
}

void AttendanceWidget::refreshStats()
{
    // 总员工数
    int totalEmps = DatabaseManager::instance().getEmployeeCount();
    totalEmployeesLabel->setText(QString("总员工数：%1 人").arg(totalEmps));

    // 今日出勤人数
    int todayCount = DatabaseManager::instance().getTodayAttendanceCount();
    todayAttendanceLabel->setText(QString("今日出勤：%1 人").arg(todayCount));

    // 计算出勤率（基于当前查询范围）
    QDate start = startDateEdit->date();
    Q_UNUSED(start);
    QDate end = endDateEdit->date();
    Q_UNUSED(end);
    
    if (totalEmps > 0) {
        double rate = (double)todayCount / totalEmps * 100.0;
        attendanceRateLabel->setText(QString("出勤率：%1%").arg(rate, 0, 'f', 1));
        attendanceRateBar->setValue((int)rate);
        
        // 根据出勤率设置进度条颜色
        if (rate >= 90) {
            attendanceRateBar->setStyleSheet("QProgressBar::chunk { background-color: #27ae60; }");
        } else if (rate >= 70) {
            attendanceRateBar->setStyleSheet("QProgressBar::chunk { background-color: #f39c12; }");
        } else {
            attendanceRateBar->setStyleSheet("QProgressBar::chunk { background-color: #e74c3c; }");
        }
    } else {
        attendanceRateLabel->setText("出勤率：--");
        attendanceRateBar->setValue(0);
    }

    // 部门统计
    QMap<QString, int> deptStats = DatabaseManager::instance().getDepartmentStats(start);
    QString deptInfo;
    
    auto allEmployees = DatabaseManager::instance().getAllEmployees();
    QMap<QString, int> deptTotal;
    for (const auto& emp : allEmployees) {
        deptTotal[emp.department]++;
    }
    
    for (auto it = deptTotal.constBegin(); it != deptTotal.constEnd(); ++it) {
        QString dept = it.key();
        int total = it.value();
        int attended = deptStats.value(dept, 0);
        double deptRate = total > 0 ? (double)attended / total * 100.0 : 0.0;
        
        deptInfo += QString("• %1: %2/%3 (%4%)\n")
                     .arg(dept)
                     .arg(attended)
                     .arg(total)
                     .arg(deptRate, 0, 'f', 1);
    }
    
    if (deptInfo.isEmpty()) {
        deptInfo = "暂无数据";
    }
    
    departmentStatsText->setText(deptInfo.trimmed());
}

void AttendanceWidget::exportToCSV()
{
    if (recordsTable->rowCount() == 0) {
        QMessageBox::information(this, "提示", "没有可导出的数据！");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出考勤记录",
        QString("attendance_export_%1.csv").arg(QDate::currentDate().toString("yyyyMMdd")),
        "CSV 文件 (*.csv)"
    );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "错误", "无法创建文件！\n" + file.errorString());
        return;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");

    // 写入表头
    QStringList headers;
    for (int i = 0; i < recordsTable->columnCount(); ++i) {
        headers << recordsTable->horizontalHeaderItem(i)->text();
    }
    stream << headers.join(",") << "\n";

    // 写入数据行
    for (int row = 0; row < recordsTable->rowCount(); ++row) {
        QStringList rowData;
        for (int col = 0; col < recordsTable->columnCount(); ++col) {
            QTableWidgetItem *item = recordsTable->item(row, col);
            rowData << (item ? item->text() : "");
        }
        stream << rowData.join(",") << "\n";
    }

    file.close();

    QMessageBox::information(this, "导出成功", 
        QString("考勤记录已成功导出到：\n%1\n\n共 %2 条记录。")
        .arg(fileName)
        .arg(recordsTable->rowCount()));
}
