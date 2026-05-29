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

bool FaceRecognizer::initializeDetector(const std::string& yunetModelPath)
{
    if (faceDetector.loadModel(yunetModelPath)) {
        detectorReady = true;
        std::cout << "[FaceRec] ✅ YuNet检测器初始化成功" << std::endl;
        return true;
    }
    detectorReady = false;
    return false;
}

bool FaceRecognizer::initializeRecognizer(const std::string& sfaceModelPath)
{
    if (dnnRecognizer.initialize(sfaceModelPath)) {
        recognizerReady = true;
        std::cout << "[FaceRec] ✅ SFace识别器初始化成功" << std::endl;
        return true;
    }
    recognizerReady = false;
    return false;
}

bool FaceRecognizer::isInitialized() const
{
    return detectorReady && recognizerReady;
}

bool FaceRecognizer::trainModel(const std::vector<cv::Mat>& images, const std::vector<int>& labels)
{
    if (images.empty() || labels.empty() || images.size() != labels.size()) {
        std::cerr << "[FaceRec] 错误：无效的训练数据" << std::endl;
        return false;
    }

    if (!recognizerReady) {
        std::cerr << "[FaceRec] 错误：SFace识别器未初始化" << std::endl;
        return false;
    }

    try {
        for (size_t i = 0; i < images.size(); ++i) {
            int label = labels[i];
            
            auto it = employeeMap.find(label);
            std::string name = (it != employeeMap.end()) ? it->second.name : "";
            
            // 使用 extractFeatureFromCropped 从裁剪后的人脸图像提取特征
            cv::Mat feature = dnnRecognizer.extractFeatureFromCropped(images[i]);
            
            if (!feature.empty()) {
                dnnRecognizer.registerEmployee(label, name, feature);
                if (it != employeeMap.end()) {
                    it->second.faceImage = images[i];
                }
                std::cout << "[FaceRec] ✅ 特征提取成功: ID=" << label 
                          << ", 姓名=" << name << std::endl;
            } else {
                std::cerr << "[FaceRec] ⚠️ 无法为员工 " << label << " 提取特征" << std::endl;
            }
        }

        std::cout << "[FaceRec] ✅ 训练完成 - " << images.size() << " 个样本, " 
                  << dnnRecognizer.getDatabaseSize() << " 名员工" << std::endl;
        
        saveModel(modelPath);
        return true;
        
    } catch (const cv::Exception& e) {
        std::cerr << "[FaceRec] ❌ 训练异常: " << e.what() << std::endl;
        return false;
    }
}

// 使用原始帧+YuNet检测行训练
// 关键：与识别时使用完全相同的特征提取方式
// fr->alignCrop(originalFrame, faceRow) → fr->feature(alignedFace)
bool FaceRecognizer::trainModelWithFrame(int label, const cv::Mat& originalFrame, const cv::Mat& faceRow)
{
    if (!recognizerReady || originalFrame.empty() || faceRow.empty()) {
        std::cerr << "[FaceRec] 错误：参数无效或识别器未初始化" << std::endl;
        return false;
    }
    
    try {
        auto it = employeeMap.find(label);
        std::string name = (it != employeeMap.end()) ? it->second.name : "";
        
        // 使用与识别时完全相同的特征提取方式！
        // alignCrop(原始帧, 检测行) → feature(对齐图)
        cv::Mat feature = dnnRecognizer.extractFeature(originalFrame, faceRow);
        
        if (!feature.empty()) {
            dnnRecognizer.registerEmployee(label, name, feature);
            std::cout << "[FaceRec] ✅ 特征提取成功(alignCrop): ID=" << label 
                      << ", 姓名=" << name << std::endl;
        } else {
            std::cerr << "[FaceRec] ⚠️ 无法为员工 " << label << " 提取特征" << std::endl;
            return false;
        }
        
        saveModel(modelPath);
        return true;
        
    } catch (const cv::Exception& e) {
        std::cerr << "[FaceRec] ❌ 训练异常: " << e.what() << std::endl;
        return false;
    }
}

// 核心识别方法：传入原始图像 + YuNet检测行
// 参考代码的做法：fr->alignCrop(img, faces.row(r), aligned_img)
// 关键：直接传 YuNet 的原始检测行（包含5个关键点），让 SFace 自动对齐
int FaceRecognizer::predictFace(const cv::Mat& originalImage, const cv::Mat& faceRow, double* confidence)
{
    if (originalImage.empty() || faceRow.empty()) {
        if (confidence) *confidence = -1.0;
        return -1;
    }

    if (!recognizerReady) {
        if (confidence) *confidence = -1.0;
        return -1;
    }

    if (dnnRecognizer.getDatabaseSize() == 0) {
        if (confidence) *confidence = -1.0;
        return -1;
    }

    // 使用 SFace 内置的 recognize 方法
    // 内部会调用 alignCrop(originalImage, faceRow) 利用关键点对齐
    double sim = 0.0;
    int matchId = dnnRecognizer.recognize(originalImage, faceRow, sim, 0.363);
    
    if (confidence) {
        *confidence = sim * 100.0;  // 转换为0-100范围
    }
    
    return matchId;
}

bool FaceRecognizer::saveModel(const std::string& path)
{
    try {
        cv::FileStorage fs(path, cv::FileStorage::WRITE);
        if (!fs.isOpened()) return false;

        fs << "numEmployees" << (int)employeeMap.size();
        
        int idx = 0;
        for (const auto& pair : employeeMap) {
            std::string prefix = "emp_" + std::to_string(idx);
            fs << prefix + "_id" << pair.second.id;
            fs << prefix + "_name" << pair.second.name;
            fs << prefix + "_department" << pair.second.department;
            idx++;
        }

        fs.release();
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "[FaceRec] ❌ 保存异常: " << e.what() << std::endl;
        return false;
    }
}

bool FaceRecognizer::loadModel(const std::string& path)
{
    try {
        cv::FileStorage fs(path, cv::FileStorage::READ);
        if (!fs.isOpened()) return false;

        int numEmployees;
        fs["numEmployees"] >> numEmployees;

        employeeMap.clear();

        for (int i = 0; i < numEmployees; ++i) {
            std::string prefix = "emp_" + std::to_string(i);
            
            EmployeeInfo info;
            fs[prefix + "_id"] >> info.id;
            fs[prefix + "_name"] >> info.name;
            fs[prefix + "_department"] >> info.department;

            employeeMap[info.id] = info;
        }

        fs.release();
        
        std::cout << "[FaceRec] ✅ 已加载模型: " << path 
                  << " (共 " << employeeMap.size() << " 名员工)" << std::endl;
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "[FaceRec] ❌ 加载异常: " << e.what() << std::endl;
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
}

EmployeeInfo FaceRecognizer::getEmployeeInfo(int label) const
{
    auto it = employeeMap.find(label);
    if (it != employeeMap.end()) {
        return it->second;
    }
    return EmployeeInfo{-1, "", "", cv::Mat()};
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
    dnnRecognizer.clearDatabase();
}