#ifndef EMPLOYEEMANAGER_H
#define EMPLOYEEMANAGER_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QTableWidget>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QTimer>

#include "facedetector.h"
#include "facerecognizer.h"

QT_BEGIN_NAMESPACE
namespace Ui { class EmployeeManager; }
QT_END_NAMESPACE

class EmployeeManager : public QDialog
{
    Q_OBJECT

public:
    explicit EmployeeManager(QWidget *parent = nullptr, 
                            FaceDetector *detector = nullptr,
                            FaceRecognizer *recognizer = nullptr);
    ~EmployeeManager();

private slots:
    void captureFace();
    void registerEmployee();
    void deleteSelectedEmployee();
    void refreshEmployeeList();
    void onTableSelectionChanged();
    void updateCameraFrame();

private:
    Ui::EmployeeManager *ui;
    
    // UI 组件
    QLabel *cameraPreview;
    QLabel *capturedFace;
    QLineEdit *nameEdit;
    QComboBox *departmentCombo;
    QPushButton *captureBtn;
    QPushButton *registerBtn;
    QPushButton *deleteBtn;
    QPushButton *refreshBtn;
    QTableWidget *employeeTable;
    
    // 外部组件引用
    FaceDetector *faceDetector;
    FaceRecognizer *faceRecognizer;
    
    // 摄像头相关
    cv::VideoCapture tempCamera;
    QTimer *cameraTimer;
    bool isCameraOpenForCapture = false;
    cv::Mat capturedImage;
    
    // 初始化函数
    void setupUI();
    void setupConnections();
    void populateDepartments();
    
    // 辅助函数
    QImage cvMatToQImage(const cv::Mat& mat);
    void openTempCamera();
    void closeTempCamera();
    bool validateInput();
};

#endif // EMPLOYEEMANAGER_H
