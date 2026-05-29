#ifndef FACEDETECTOR_H
#define FACEDETECTOR_H

#include <opencv4/opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>
#include <vector>

class FaceDetector
{
public:
    FaceDetector();
    ~FaceDetector();

    bool loadModel(const std::string& modelPath);
    
    // 核心方法：检测人脸，返回 YuNet 原始输出矩阵（N×15）
    // 每行包含：[x, y, w, h, re_x, re_y, le_x, le_y, nt_x, nt_y, rcm_x, rcm_y, lcm_x, lcm_y, score]
    cv::Mat detectFacesRaw(const cv::Mat& frame);
    
    // 兼容接口：返回边界框列表
    std::vector<cv::Rect> detectFaces(const cv::Mat& frame);
    
    // 获取最大的人脸边界框（注册时使用）
    cv::Rect getLargestFace(const cv::Mat& frame);

    void setInputSize(const cv::Size& size);

private:
    cv::Ptr<cv::FaceDetectorYN> detector;
    cv::Size inputSize = cv::Size(320, 320);
    float scoreThreshold = 0.9f;
    bool isLoaded = false;
};

#endif // FACEDETECTOR_H