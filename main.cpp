#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // 设置应用程序信息
    a.setApplicationName("人脸考勤系统");
    a.setApplicationVersion("1.0");
    a.setOrganizationName("FaceAttendance");
    
    MainWindow w;
    w.show();
    
    return a.exec();
}
