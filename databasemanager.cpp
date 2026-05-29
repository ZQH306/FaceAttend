#include "databasemanager.h"
#include <QDebug>
#include <QDir>
#include <QCoreApplication>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager()
{
}

DatabaseManager::~DatabaseManager()
{
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::initialize()
{
    QDir dir(QCoreApplication::applicationDirPath());
    while (!dir.isRoot()) {
        if (dir.exists("models")) {
            break;
        }
        dir.cdUp();
    }
    QString projectRoot = dir.absolutePath();
    dbPath = projectRoot + "/attendance.db";
    
    qDebug() << "[PATH] Database path set to:" << dbPath;

    if (QSqlDatabase::contains("attendance_conn")) {
        db = QSqlDatabase::database("attendance_conn");
    } else {
        db = QSqlDatabase::addDatabase("QSQLITE", "attendance_conn");
        db.setDatabaseName(dbPath);
    }

    if (!db.open()) {
        qDebug() << "Error: Could not open database:" << db.lastError().text();
        return false;
    }

    if (!createTables()) {
        qDebug() << "Error: Could not create tables";
        return false;
    }

    qDebug() << "Database initialized successfully:" << dbPath;

    fixRegistrationTimezone();

    return true;
}

bool DatabaseManager::isOpen() const
{
    return db.isOpen();
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(db);

    // 创建员工表
    QString createEmployeesTable = R"(
        CREATE TABLE IF NOT EXISTS employees (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            department TEXT DEFAULT '未分配',
            face_image_path TEXT,
            register_time DATETIME DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createEmployeesTable)) {
        qDebug() << "Error creating employees table:" << query.lastError().text();
        return false;
    }

    // 创建考勤记录表
    QString createAttendanceTable = R"(
        CREATE TABLE IF NOT EXISTS attendance_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            employee_id INTEGER NOT NULL,
            employee_name TEXT NOT NULL,
            check_in_time DATETIME NOT NULL,
            check_out_time DATETIME,
            status TEXT DEFAULT '正常',
            note TEXT DEFAULT '',
            FOREIGN KEY (employee_id) REFERENCES employees(id)
        )
    )";

    if (!query.exec(createAttendanceTable)) {
        qDebug() << "Error creating attendance table:" << query.lastError().text();
        return false;
    }

    // 创建索引以提高查询性能
    QString createIndex = R"(
        CREATE INDEX IF NOT EXISTS idx_attendance_employee_id 
        ON attendance_records(employee_id)
    )";

    if (!query.exec(createIndex)) {
        qDebug() << "Warning: Could not create index:" << query.lastError().text();
    }

    return true;
}

bool DatabaseManager::addEmployee(int employeeId, const QString& name, const QString& department, const QString& faceImagePath)
{
    QSqlQuery checkQuery(db);
    checkQuery.prepare("SELECT COUNT(*) FROM employees WHERE id = ?");
    checkQuery.addBindValue(employeeId);
    if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        qDebug() << "Error adding employee: ID" << employeeId << "already exists";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("INSERT INTO employees (id, name, department, face_image_path, register_time) VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(employeeId);
    query.addBindValue(name);
    query.addBindValue(department);
    query.addBindValue(faceImagePath);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));

    if (!query.exec()) {
        qDebug() << "Error adding employee:" << query.lastError().text();
        return false;
    }

    qDebug() << "Employee added successfully: ID=" << employeeId << ", Name=" << name;
    return true;
}

bool DatabaseManager::deleteEmployee(int employeeId)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM employees WHERE id = ?");
    query.addBindValue(employeeId);

    if (!query.exec()) {
        qDebug() << "Error deleting employee:" << query.lastError().text();
        return false;
    }

    qDebug() << "Employee deleted successfully, ID:" << employeeId;
    return true;
}

bool DatabaseManager::updateEmployee(int employeeId, const QString& name, const QString& department)
{
    QSqlQuery query(db);
    query.prepare("UPDATE employees SET name = ?, department = ? WHERE id = ?");
    query.addBindValue(name);
    query.addBindValue(department);
    query.addBindValue(employeeId);

    if (!query.exec()) {
        qDebug() << "Error updating employee:" << query.lastError().text();
        return false;
    }

    qDebug() << "Employee updated successfully, ID:" << employeeId;
    return true;
}

std::vector<EmployeeRecord> DatabaseManager::getAllEmployees()
{
    std::vector<EmployeeRecord> employees;
    QSqlQuery query(db);
    query.exec("SELECT * FROM employees ORDER BY id");

    while (query.next()) {
        EmployeeRecord record;
        record.id = query.value(0).toInt();
        record.name = query.value(1).toString();
        record.department = query.value(2).toString();
        record.faceImagePath = query.value(3).toString();
        record.registerTime = query.value(4).toDateTime();
        employees.push_back(record);
    }

    return employees;
}

EmployeeRecord DatabaseManager::getEmployeeById(int employeeId)
{
    QSqlQuery query(db);
    query.prepare("SELECT * FROM employees WHERE id = ?");
    query.addBindValue(employeeId);

    // [FIX] 执行查询（之前缺少这行导致查询从未执行）
    if (!query.exec()) {
        qDebug() << "[ERROR] getEmployeeById exec failed:" << query.lastError().text();
        return EmployeeRecord{-1, "", "", "", QDateTime()};
    }

    if (query.next()) {
        EmployeeRecord record;
        record.id = query.value(0).toInt();
        record.name = query.value(1).toString();
        record.department = query.value(2).toString();
        record.faceImagePath = query.value(3).toString();
        record.registerTime = query.value(4).toDateTime();
        return record;
    }

    return EmployeeRecord{-1, "", "", "", QDateTime()};
}

int DatabaseManager::getEmployeeCount()
{
    QSqlQuery query(db);
    query.exec("SELECT COUNT(*) FROM employees");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::checkIn(int employeeId, const QString& note)
{
    // 获取员工信息
    EmployeeRecord emp = getEmployeeById(employeeId);
    if (emp.id == -1) {
        qDebug() << "[CHECK-IN] ERROR: Employee" << employeeId << "not found";
        return false;
    }

    // 检查今天是否已经打卡
    QSqlQuery checkQuery(db);
    checkQuery.prepare("SELECT COUNT(*) FROM attendance_records WHERE employee_id = ? AND DATE(check_in_time) = DATE('now')");
    checkQuery.addBindValue(employeeId);

    if (!checkQuery.exec()) {
        qWarning() << "[CHECK-IN] Query failed:" << checkQuery.lastError().text();
        return false;
    }

    if (checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        qDebug() << "[CHECK-IN] BLOCKED: Employee" << emp.name << "already checked in today";
        
        // 检查是否已签退（如果未签退则提示用户签退）
        QSqlQuery checkoutCheck(db);
        checkoutCheck.prepare("SELECT check_out_time FROM attendance_records WHERE employee_id = ? AND DATE(check_in_time) = DATE('now') ORDER BY check_in_time DESC LIMIT 1");
        checkoutCheck.addBindValue(employeeId);
        
        if (checkoutCheck.exec() && checkoutCheck.next() && checkoutCheck.value(0).isNull()) {
            qDebug() << "[CHECK-IN] INFO: User should check OUT, not IN";
        }
        
        return false;
    }

    // 判断是否迟到
    QTime currentTime = QTime::currentTime();
    QString status = (currentTime > QTime(9, 0, 0)) ? "迟到" : "正常";

    // 插入签到记录
    QSqlQuery query(db);
    query.prepare("INSERT INTO attendance_records (employee_id, employee_name, check_in_time, status, note) VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(employeeId);
    query.addBindValue(emp.name);
    query.addBindValue(QDateTime::currentDateTime());
    query.addBindValue(status);
    query.addBindValue(note);

    if (!query.exec()) {
        qWarning() << "[CHECK-IN] Insert failed:" << query.lastError().text();
        return false;
    }

    qDebug() << "[CHECK-IN] SUCCESS:" << emp.name << "- Status:" << status;
    return true;
}

bool DatabaseManager::checkOut(int employeeId, const QString& note)
{
    // 查找今天的签到记录
    QSqlQuery query(db);
    query.prepare("SELECT id, check_out_time FROM attendance_records WHERE employee_id = ? AND DATE(check_in_time) = DATE('now') ORDER BY check_in_time DESC LIMIT 1");
    query.addBindValue(employeeId);

    // [FIX] 执行查询
    if (!query.exec() || !query.next()) {
        qDebug() << "Error: No check-in record found for today or query failed";
        return false;
    }

    int recordId = query.value(0).toInt();
    QVariant existingCheckout = query.value(1);
    
    // 如果已经签退过，不允许再次签退
    if (!existingCheckout.isNull()) {
        qDebug() << "Warning: Already checked out today";
        return false;
    }

    // 判断是否早退（假设18:00为下班时间）
    QTime currentTime = QTime::currentTime();
    QTime workEndTime(18, 0, 0);
    QString status = "正常";
    if (currentTime < workEndTime) {
        status = "早退";
    }

    // 更新签退时间
    QSqlQuery updateQuery(db);
    updateQuery.prepare("UPDATE attendance_records SET check_out_time = ?, status = ?, note = ? WHERE id = ?");
    updateQuery.addBindValue(QDateTime::currentDateTime());
    updateQuery.addBindValue(status);
    updateQuery.addBindValue(note);
    updateQuery.addBindValue(recordId);

    if (!updateQuery.exec()) {
        qDebug() << "Error checking out:" << updateQuery.lastError().text();
        return false;
    }

    qDebug() << "Check-out successful for employee ID:" << employeeId;
    return true;
}

std::vector<AttendanceRecord> DatabaseManager::getAttendanceByDate(const QDate& date)
{
    std::vector<AttendanceRecord> records;
    QSqlQuery query(db);
    
    if (date.isValid()) {
        query.prepare("SELECT * FROM attendance_records WHERE DATE(check_in_time) = ? ORDER BY check_in_time");
        query.addBindValue(date.toString("yyyy-MM-dd"));
        
        // [FIX] 执行prepare后的查询
        if (!query.exec()) {
            qDebug() << "Error in getAttendanceByDate:" << query.lastError().text();
            return records;
        }
    } else {
        query.exec("SELECT * FROM attendance_records WHERE DATE(check_in_time) = DATE('now') ORDER BY check_in_time");
    }

    while (query.next()) {
        AttendanceRecord record;
        record.id = query.value(0).toInt();
        record.employeeId = query.value(1).toInt();
        record.employeeName = query.value(2).toString();
        record.checkInTime = query.value(3).toDateTime();
        record.status = query.value(5).toString();
        record.note = query.value(6).toString();
        records.push_back(record);
    }

    return records;
}

std::vector<AttendanceRecord> DatabaseManager::getAttendanceByEmployee(int employeeId, const QDate& startDate, const QDate& endDate)
{
    std::vector<AttendanceRecord> records;
    QSqlQuery query(db);

    if (startDate.isValid() && endDate.isValid()) {
        query.prepare("SELECT * FROM attendance_records WHERE employee_id = ? AND DATE(check_in_time) BETWEEN ? AND ? ORDER BY check_in_time");
        query.addBindValue(employeeId);
        query.addBindValue(startDate.toString("yyyy-MM-dd"));
        query.addBindValue(endDate.toString("yyyy-MM-dd"));
        
        // [FIX]
        if (!query.exec()) {
            qDebug() << "Error in getAttendanceByEmployee:" << query.lastError().text();
            return records;
        }
    } else {
        query.prepare("SELECT * FROM attendance_records WHERE employee_id = ? ORDER BY check_in_time DESC LIMIT 30");
        query.addBindValue(employeeId);
        
        // [FIX]
        if (!query.exec()) {
            qDebug() << "Error in getAttendanceByEmployee:" << query.lastError().text();
            return records;
        }
    }

    while (query.next()) {
        AttendanceRecord record;
        record.id = query.value(0).toInt();
        record.employeeId = query.value(1).toInt();
        record.employeeName = query.value(2).toString();
        record.checkInTime = query.value(3).toDateTime();
        record.status = query.value(5).toString();
        record.note = query.value(6).toString();
        records.push_back(record);
    }

    return records;
}

std::vector<AttendanceRecord> DatabaseManager::getAttendanceByDateRange(const QDate& startDate, const QDate& endDate)
{
    std::vector<AttendanceRecord> records;
    QSqlQuery query(db);
    
    query.prepare("SELECT * FROM attendance_records WHERE DATE(check_in_time) BETWEEN ? AND ? ORDER BY check_in_time");
    query.addBindValue(startDate.toString("yyyy-MM-dd"));
    query.addBindValue(endDate.toString("yyyy-MM-dd"));

    // [FIX]
    if (!query.exec()) {
        qDebug() << "Error in getAttendanceByDateRange:" << query.lastError().text();
        return records;
    }

    while (query.next()) {
        AttendanceRecord record;
        record.id = query.value(0).toInt();
        record.employeeId = query.value(1).toInt();
        record.employeeName = query.value(2).toString();
        record.checkInTime = query.value(3).toDateTime();
        record.status = query.value(5).toString();
        record.note = query.value(6).toString();
        records.push_back(record);
    }

    return records;
}

int DatabaseManager::getTodayAttendanceCount()
{
    QSqlQuery query(db);
    query.exec("SELECT COUNT(DISTINCT employee_id) FROM attendance_records WHERE DATE(check_in_time) = DATE('now')");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

std::pair<int, int> DatabaseManager::getMonthlyStats(int year, int month)
{
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT COUNT(DISTINCT DATE(check_in_time)), COUNT(*)
        FROM attendance_records 
        WHERE strftime('%Y', check_in_time) = ? AND strftime('%m', check_in_time) = ?
    )");
    query.addBindValue(QString::number(year));
    query.addBindValue(QString("%1").arg(month, 2, 10, QChar('0')));

    // [FIX]
    if (!query.exec() || !query.next()) {
        return {0, 0};
    }
    
    return {query.value(0).toInt(), query.value(1).toInt()};
}

double DatabaseManager::getAttendanceRate(int employeeId, const QDate& startDate, const QDate& endDate)
{
    // 计算应出勤工作日数（简化版，排除周末）
    int totalDays = startDate.daysTo(endDate) + 1;
    int workDays = 0;
    for (int i = 0; i < totalDays; ++i) {
        QDate current = startDate.addDays(i);
        if (current.dayOfWeek() <= 5) { // 周一到周五
            workDays++;
        }
    }

    if (workDays == 0) return 0.0;

    auto records = getAttendanceByEmployee(employeeId, startDate, endDate);
    int attendedDays = 0;
    QSet<QDate> uniqueDates;
    for (const auto& record : records) {
        uniqueDates.insert(record.checkInTime.date());
    }
    attendedDays = uniqueDates.size();

    return (double)attendedDays / workDays * 100.0;
}

QMap<QString, int> DatabaseManager::getDepartmentStats(const QDate& date)
{
    QMap<QString, int> stats;
    QSqlQuery query(db);
    
    if (date.isValid()) {
        query.prepare(R"(
            SELECT e.department, COUNT(a.employee_id)
            FROM employees e
            LEFT JOIN attendance_records a ON e.id = a.employee_id AND DATE(a.check_in_time) = ?
            GROUP BY e.department
        )");
        query.addBindValue(date.toString("yyyy-MM-dd"));
        
        // [FIX]
        if (!query.exec()) {
            qDebug() << "Error in getDepartmentStats:" << query.lastError().text();
            return stats;
        }
    } else {
        query.exec(R"(
            SELECT e.department, COUNT(a.employee_id)
            FROM employees e
            LEFT JOIN attendance_records a ON e.id = a.employee_id AND DATE(a.check_in_time) = DATE('now')
            GROUP BY e.department
        )");
    }

    while (query.next()) {
        stats[query.value(0).toString()] = query.value(1).toInt();
    }

    return stats;
}

bool DatabaseManager::fixRegistrationTimezone()
{
    QSqlQuery query(db);
    query.exec("SELECT id, register_time FROM employees");

    int fixedCount = 0;
    while (query.next()) {
        int id = query.value(0).toInt();
        QDateTime regTime = query.value(1).toDateTime();

        if (regTime.isValid()) {
            Qt::TimeSpec spec = regTime.timeSpec();
            if (spec == Qt::UTC) {
                QDateTime localTime = regTime.toLocalTime();
                QSqlQuery updateQuery(db);
                updateQuery.prepare("UPDATE employees SET register_time = ? WHERE id = ?");
                updateQuery.addBindValue(localTime.toString("yyyy-MM-dd hh:mm:ss"));
                updateQuery.addBindValue(id);
                if (updateQuery.exec()) {
                    fixedCount++;
                }
            }
        }
    }

    if (fixedCount > 0) {
        qDebug() << "[DB] ✅ 修正了" << fixedCount << "条注册时间的时区问题(UTC→本地时间)";
    }

    return true;
}
