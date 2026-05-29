#include "facedetector.h"
#include <iostream>

FaceDetector::FaceDetector()
{
}

FaceDetector::~FaceDetector()
{
}

bool FaceDetector::loadModel(const std::string& modelPath)
{
    try {
        detector = cv::FaceDetectorYN::create(
            modelPath, "", inputSize, scoreThreshold);
        
        if (detector.empty()) {
            std::cerr << "[FaceDetector] ❌ 无法创建YuNet检测器" << std::endl;
            isLoaded = false;
            return false;
        }
        
        isLoaded = true;
        std::cout << "[FaceDetector] ✅ YuNet模型加载成功" << std::endl;
        return true;
        
    } catch (const cv::Exception& e) {
        std::cerr << "[FaceDetector] ❌ 加载异常: " << e.what() << std::endl;
        isLoaded = false;
        return false;
    }
}

// 核心方法：返回 YuNet 原始输出矩阵
// 参考代码的做法：fd->detect(img, faces) 直接使用 faces 矩阵
cv::Mat FaceDetector::detectFacesRaw(const cv::Mat& frame)
{
    if (!isLoaded || frame.empty() || detector.empty()) {
        return cv::Mat();
    }
    
    try {
        detector->setInputSize(frame.size());
        
        cv::Mat faces;
        int numFaces = detector->detect(frame, faces);
        
        if (numFaces <= 0 || faces.empty()) {
            return cv::Mat();
        }
        
        return faces;
        
    } catch (const cv::Exception& e) {
        std::cerr << "[FaceDetector] 检测异常: " << e.what() << std::endl;
        return cv::Mat();
    }
}

// 兼容接口：返回边界框列表
std::vector<cv::Rect> FaceDetector::detectFaces(const cv::Mat& frame)
{
    std::vector<cv::Rect> bboxes;
    
    cv::Mat faces = detectFacesRaw(frame);
    
    if (faces.empty()) {
        return bboxes;
    }
    
    for (int r = 0; r < faces.rows; ++r) {
        int x = static_cast<int>(faces.at<float>(r, 0));
        int y = static_cast<int>(faces.at<float>(r, 1));
        int w = static_cast<int>(faces.at<float>(r, 2));
        int h = static_cast<int>(faces.at<float>(r, 3));
        
        if (w > 0 && h > 0) {
            bboxes.push_back(cv::Rect(x, y, w, h));
        }
    }
    
    return bboxes;
}

cv::Rect FaceDetector::getLargestFace(const cv::Mat& frame)
{
    std::vector<cv::Rect> faces = detectFaces(frame);
    
    if (faces.empty()) {
        return cv::Rect();
    }
    
    cv::Rect largest = faces[0];
    for (const auto& f : faces) {
        if (f.area() > largest.area()) {
            largest = f;
        }
    }
    
    return largest;
}

void FaceDetector::setInputSize(const cv::Size& size)
{
    inputSize = size;
    if (!detector.empty()) {
        detector->setInputSize(size);
    }
}