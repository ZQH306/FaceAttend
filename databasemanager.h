#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QtSql/QtSql>
#include <QString>
#include <QDateTime>
#include <vector>

struct AttendanceRecord {
    int id;
    int employeeId;
    QString employeeName;
    QDateTime checkInTime;
    QString status; // "正常", "迟到", "早退"
    QString note;
};

struct EmployeeRecord {
    int id;
    QString name;
    QString department;
    QString faceImagePath;
    QDateTime registerTime;
};

class DatabaseManager
{
public:
    static DatabaseManager& instance();
    
    bool initialize();
    bool isOpen() const;
    
    // 员工管理
    bool addEmployee(int employeeId, const QString& name, const QString& department, const QString& faceImagePath);
    bool deleteEmployee(int employeeId);
    bool updateEmployee(int employeeId, const QString& name, const QString& department);
    bool fixRegistrationTimezone();
    std::vector<EmployeeRecord> getAllEmployees();
    EmployeeRecord getEmployeeById(int employeeId);
    int getEmployeeCount();
    
    // 考勤记录管理
    bool checkIn(int employeeId, const QString& note = "");
    bool checkOut(int employeeId, const QString& note = "");
    std::vector<AttendanceRecord> getAttendanceByDate(const QDate& date);
    std::vector<AttendanceRecord> getAttendanceByEmployee(int employeeId, 
                                                          const QDate& startDate = QDate(), 
                                                          const QDate& endDate = QDate());
    std::vector<AttendanceRecord> getAttendanceByDateRange(const QDate& startDate, const QDate& endDate);
    int getTodayAttendanceCount();
    std::pair<int, int> getMonthlyStats(int year, int month); // 返回 (出勤天数, 应出勤天数)
    
    // 统计功能
    double getAttendanceRate(int employeeId, const QDate& startDate, const QDate& endDate);
    QMap<QString, int> getDepartmentStats(const QDate& date);

private:
    DatabaseManager();
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    
    QSqlDatabase db;
    QString dbPath = "attendance.db";
    
    bool createTables();
};

#endif // DATABASEMANAGER_H
