#ifndef DNN_RECOGNIZER_H
#define DNN_RECOGNIZER_H

#include <opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>
#include <vector>
#include <string>
#include <map>

class DNNRecognizer {
public:
    DNNRecognizer();
    ~DNNRecognizer();

    bool initialize(const std::string& modelPath = "models/face_recognizer_fast.onnx");
    
    bool isModelLoaded() const;

    // 核心方法：从原始图像 + YuNet检测行提取特征
    // face_row 是 YuNet 输出的 1x15 矩阵（包含关键点信息）
    cv::Mat extractFeature(const cv::Mat& originalImage, const cv::Mat& faceRow);
    
    // 兼容接口：从已裁剪的人脸图像提取特征
    cv::Mat extractFeatureFromCropped(const cv::Mat& faceImage);

    // 使用 SFace 内置 match() 函数比对特征
    double match(const cv::Mat& feature1, const cv::Mat& feature2);

    // 注册员工
    bool registerEmployee(int id, const std::string& name, const cv::Mat& feature);

    // 识别：在数据库中查找最佳匹配
    int recognize(const cv::Mat& originalImage, const cv::Mat& faceRow, 
                  double& confidence, double threshold = 0.363);

    void removeEmployee(int id);
    void clearDatabase();
    size_t getDatabaseSize() const;

private:
    cv::Ptr<cv::FaceRecognizerSF> fr;
    std::map<int, std::pair<std::string, cv::Mat>> database;  // id -> (name, feature)
    bool isInitialized = false;
};

#endif