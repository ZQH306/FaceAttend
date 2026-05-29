#ifndef FACERECOGNIZER_H
#define FACERECOGNIZER_H

#include <opencv4/opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <map>
#include "dnn_recognizer.h"
#include "facedetector.h"

struct EmployeeInfo {
    int id;
    std::string name;
    std::string department;
    cv::Mat faceImage;
};

class FaceRecognizer
{
public:
    FaceRecognizer();
    ~FaceRecognizer();

    bool initializeDetector(const std::string& yunetModelPath);
    bool initializeRecognizer(const std::string& sfaceModelPath);
    
    bool isInitialized() const;

    // 训练模型（注册时调用，立即提取特征）
    bool trainModel(const std::vector<cv::Mat>& images, const std::vector<int>& labels);
    
    // 使用原始帧+YuNet检测行训练（与识别时一致的特征提取方式）
    bool trainModelWithFrame(int label, const cv::Mat& originalFrame, const cv::Mat& faceRow);
    
    // 核心识别方法：传入原始图像 + YuNet检测行
    // 参考代码的做法：直接传 faces.row(r) 给识别器
    int predictFace(const cv::Mat& originalImage, const cv::Mat& faceRow, double* confidence = nullptr);
    
    bool saveModel(const std::string& path);
    bool loadModel(const std::string& path);
    
    void addEmployee(int label, const std::string& name, const std::string& department);
    EmployeeInfo getEmployeeInfo(int label) const;
    std::vector<EmployeeInfo> getAllEmployees() const;
    void clearEmployees();

private:
    FaceDetector faceDetector;
    DNNRecognizer dnnRecognizer;
    
    std::map<int, EmployeeInfo> employeeMap;
    std::string modelPath = "face_model.yml";
    
    bool detectorReady = false;
    bool recognizerReady = false;
};

#endif // FACERECOGNIZER_H