#include "facedetector.h"
#include <iostream>

FaceDetector::FaceDetector()
    : scaleFactor(1.1)
    , minNeighbors(3)
    , minSize(30, 30)
{
}

FaceDetector::~FaceDetector()
{
}

bool FaceDetector::loadCascade(const std::string& cascadePath)
{
    if (!faceCascade.load(cascadePath)) {
        std::cerr << "Error: Could not load face cascade from " << cascadePath << std::endl;
        return false;
    }
    std::cout << "Face cascade loaded successfully from " << cascadePath << std::endl;
    return true;
}

std::vector<cv::Rect> FaceDetector::detectFaces(const cv::Mat& frame)
{
    std::vector<cv::Rect> faces;
    if (frame.empty()) {
        return faces;
    }

    cv::Mat grayFrame;
    if (frame.channels() == 3) {
        cvtColor(frame, grayFrame, cv::COLOR_BGR2GRAY);
    } else {
        grayFrame = frame.clone();
    }

    equalizeHist(grayFrame, grayFrame);
    faceCascade.detectMultiScale(grayFrame, faces, scaleFactor, minNeighbors, 0, minSize);

    return faces;
}

cv::Rect FaceDetector::getLargestFace(const cv::Mat& frame)
{
    std::vector<cv::Rect> faces = detectFaces(frame);
    
    if (faces.empty()) {
        return cv::Rect();
    }

    cv::Rect largestFace = faces[0];
    for (const auto& face : faces) {
        if (face.area() > largestFace.area()) {
            largestFace = face;
        }
    }

    return largestFace;
}

void FaceDetector::setScaleFactor(double factor)
{
    scaleFactor = factor;
}

void FaceDetector::setMinNeighbors(int neighbors)
{
    minNeighbors = neighbors;
}

void FaceDetector::setMinSize(cv::Size size)
{
    minSize = size;
}
