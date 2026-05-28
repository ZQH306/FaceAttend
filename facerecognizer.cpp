#include "facerecognizer.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <iomanip>

FaceRecognizer::FaceRecognizer()
{
}

FaceRecognizer::~FaceRecognizer()
{
}

cv::Mat FaceRecognizer::computeHistogram(const cv::Mat& faceImage)
{
    cv::Mat grayFace;
    if (faceImage.channels() == 3) {
        cvtColor(faceImage, grayFace, cv::COLOR_BGR2GRAY);
    } else {
        grayFace = faceImage.clone();
    }
    
    // 调整到统一大小
    cv::Mat resized;
    cv::resize(grayFace, resized, cv::Size(100, 100));
    
    // 计算直方图（使用 LBP 或简单的灰度直方图）
    cv::Mat hist;
    int histSize = 256;
    float range[] = {0, 256};
    const float* histRange = {range};
    
    calcHist(&resized, 1, 0, cv::Mat(), hist, 1, &histSize, &histRange);
    
    // 归一化
    normalize(hist, hist, 0, 1, cv::NORM_MINMAX);
    
    return hist;
}

double FaceRecognizer::compareFaces(const cv::Mat& hist1, const cv::Mat& hist2)
{
    if (hist1.empty() || hist2.empty()) {
        return 1.0; // 完全不相似
    }
    
    // 使用相关系数比对（值越小越相似）
    double correlation = compareHist(hist1, hist2, cv::HISTCMP_CORREL);
    
    // 转换为距离（0=完全匹配，1=完全不匹配）
    double distance = 1.0 - correlation;
    
    return distance;
}

bool FaceRecognizer::trainModel(const std::vector<cv::Mat>& images, const std::vector<int>& labels)
{
    if (images.empty() || labels.empty() || images.size() != labels.size()) {
        std::cerr << "Error: Invalid training data" << std::endl;
        return false;
    }

    try {
        for (size_t i = 0; i < images.size(); ++i) {
            int label = labels[i];
            
            auto it = employeeMap.find(label);
            if (it != employeeMap.end()) {
                // 更新已有员工的人脸数据
                it->second.faceImage = images[i];
                it->second.faceHist = computeHistogram(images[i]);
            } else {
                // 新员工，但应该先通过 addEmployee 添加信息
                EmployeeInfo info;
                info.id = label;
                info.faceImage = images[i];
                info.faceHist = computeHistogram(images[i]);
                employeeMap[label] = info;
            }
        }

        std::cout << "Face recognition model trained successfully with " << images.size() << " samples" << std::endl;
        std::cout << "Total employees: " << employeeMap.size() << std::endl;
        
        // 自动保存模型
        saveModel(modelPath);
        
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "Error training face recognizer: " << e.what() << std::endl;
        return false;
    }
}

int FaceRecognizer::predictFace(const cv::Mat& faceImage, double* confidence)
{
    if (faceImage.empty()) {
        if (confidence) *confidence = -1.0;
        return -1;
    }

    if (employeeMap.empty()) {
        if (confidence) *confidence = -1.0;
        return -1;
    }

    try {
        cv::Mat inputHist = computeHistogram(faceImage);
        
        int bestMatch = -1;
        double minDistance = 9999.0;
        
        for (const auto& pair : employeeMap) {
            double distance = compareFaces(inputHist, pair.second.faceHist);
            
            if (distance < minDistance) {
                minDistance = distance;
                bestMatch = pair.first;
            }
        }
        
        // 设置置信度（距离越小，置信度越高）
        if (confidence) {
            *confidence = minDistance * 100.0; // 转换为 0-100 的范围
        }

        // 阈值判断：如果距离太大（> 0.6），认为是不认识的人
        if (minDistance > 0.6) {
            if (confidence) *confidence = -1.0;
            return -1;
        }

        return bestMatch;
    } catch (const cv::Exception& e) {
        std::cerr << "Error predicting face: " << e.what() << std::endl;
        if (confidence) *confidence = -1.0;
        return -1;
    }
}

bool FaceRecognizer::saveModel(const std::string& path)
{
    try {
        cv::FileStorage fs(path, cv::FileStorage::WRITE);
        if (!fs.isOpened()) {
            std::cerr << "Error: Could not open model file for writing: " << path << std::endl;
            return false;
        }

        fs << "numEmployees" << (int)employeeMap.size();
        
        int idx = 0;
        for (const auto& pair : employeeMap) {
            std::string prefix = "emp_" + std::to_string(idx);
            fs << prefix + "_id" << pair.second.id;
            fs << prefix + "_name" << pair.second.name;
            fs << prefix + "_department" << pair.second.department;
            fs << prefix + "_faceHist" << pair.second.faceHist;
            idx++;
        }

        fs.release();
        
        std::cout << "Model saved to " << path << std::endl;
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "Error saving model: " << e.what() << std::endl;
        return false;
    }
}

bool FaceRecognizer::loadModel(const std::string& path)
{
    try {
        cv::FileStorage fs(path, cv::FileStorage::READ);
        if (!fs.isOpened()) {
            std::cerr << "Warning: Could not load model from " << path << std::endl;
            return false;
        }

        int numEmployees;
        fs["numEmployees"] >> numEmployees;

        employeeMap.clear();

        for (int i = 0; i < numEmployees; ++i) {
            std::string prefix = "emp_" + std::to_string(i);
            
            EmployeeInfo info;
            fs[prefix + "_id"] >> info.id;
            fs[prefix + "_name"] >> info.name;
            fs[prefix + "_department"] >> info.department;
            fs[prefix + "_faceHist"] >> info.faceHist;

            employeeMap[info.id] = info;
        }

        fs.release();
        
        std::cout << "Model loaded from " << path << " with " << employeeMap.size() << " employees" << std::endl;
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "Error loading model: " << e.what() << std::endl;
        return false;
    }
}

void FaceRecognizer::addEmployee(int label, const std::string& name, const std::string& department)
{
    EmployeeInfo info;
    info.id = label;
    info.name = name;
    info.department = department;
    employeeMap[label] = info;
    
    std::cout << "Added employee: " << name << " (ID: " << label << ")" << std::endl;
}

EmployeeInfo FaceRecognizer::getEmployeeInfo(int label) const
{
    auto it = employeeMap.find(label);
    if (it != employeeMap.end()) {
        return it->second;
    }
    return EmployeeInfo{-1, "", "", cv::Mat(), cv::Mat()};
}

std::vector<EmployeeInfo> FaceRecognizer::getAllEmployees() const
{
    std::vector<EmployeeInfo> employees;
    for (const auto& pair : employeeMap) {
        employees.push_back(pair.second);
    }
    return employees;
}

void FaceRecognizer::clearEmployees()
{
    employeeMap.clear();
}
