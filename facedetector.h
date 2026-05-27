#ifndef FACEDETECTOR_H
#define FACEDETECTOR_H

#include <opencv4/opencv2/opencv.hpp>
#include <vector>

class FaceDetector
{
public:
    FaceDetector();
    ~FaceDetector();

    bool loadCascade(const std::string& cascadePath);
    std::vector<cv::Rect> detectFaces(const cv::Mat& frame);
    cv::Rect getLargestFace(const cv::Mat& frame);
    void setScaleFactor(double factor);
    void setMinNeighbors(int neighbors);
    void setMinSize(cv::Size size);

private:
    cv::CascadeClassifier faceCascade;
    double scaleFactor;
    int minNeighbors;
    cv::Size minSize;
};

#endif // FACEDETECTOR_H
