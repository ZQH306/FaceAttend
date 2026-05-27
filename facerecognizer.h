#ifndef FACERECOGNIZER_H
#define FACERECOGNIZER_H

#include <opencv4/opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <map>

struct EmployeeInfo {
    int id;
    std::string name;
    std::string department;
    cv::Mat faceImage;
    cv::Mat faceHist;  // 存储人脸直方图用于比对
};

class FaceRecognizer
{
public:
    FaceRecognizer();
    ~FaceRecognizer();

    bool trainModel(const std::vector<cv::Mat>& images, const std::vector<int>& labels);
    int predictFace(const cv::Mat& faceImage, double* confidence = nullptr);
    bool saveModel(const std::string& path);
    bool loadModel(const std::string& path);
    
    void addEmployee(int label, const std::string& name, const std::string& department);
    EmployeeInfo getEmployeeInfo(int label) const;
    std::vector<EmployeeInfo> getAllEmployees() const;
    void clearEmployees();

private:
    // 使用直方图比对算法（无需 opencv_contrib）
    std::map<int, EmployeeInfo> employeeMap;
    std::string modelPath = "face_model.yml";
    
    // 辅助函数
    cv::Mat computeHistogram(const cv::Mat& faceImage);
    double compareFaces(const cv::Mat& hist1, const cv::Mat& hist2);
};

#endif // FACERECOGNIZER_H
