#ifndef ATTENDANCEWIDGET_H
#define ATTENDANCEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QCalendarWidget>
#include <QProgressBar>
#include <QTextEdit>

class AttendanceWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AttendanceWidget(QWidget *parent = nullptr);
    ~AttendanceWidget();

private slots:
    void onTodayClicked();
    void onThisWeekClicked();
    void onThisMonthClicked();
    void onDateRangeQuery();
    void onEmployeeSelected();
    void exportToCSV();
    void refreshStats();

private:
    // UI 组件
    QComboBox *employeeCombo;
    QDateEdit *startDateEdit;
    QDateEdit *endDateEdit;
    QPushButton *queryBtn;
    QPushButton *todayBtn;
    QPushButton *weekBtn;
    QPushButton *monthBtn;
    QPushButton *exportBtn;
    QTableWidget *recordsTable;
    
    // 统计信息组件
    QLabel *totalEmployeesLabel;
    QLabel *todayAttendanceLabel;
    QLabel *attendanceRateLabel;
    QProgressBar *attendanceRateBar;
    QTextEdit *departmentStatsText;
    
    // 初始化函数
    void setupUI();
    void setupConnections();
    void populateEmployeeList();
    
    // 辅助函数
    void loadRecords(const QDate& startDate, const QDate& endDate, int employeeId = -1);
    void updateStatistics();
    QString formatDuration(const QDateTime& checkIn, const QDateTime& checkOut = QDateTime());
};

#endif // ATTENDANCEWIDGET_H
