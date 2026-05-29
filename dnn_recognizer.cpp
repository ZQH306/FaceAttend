#include "dnn_recognizer.h"
#include <iostream>
#include <cmath>
#include <QFile>

DNNRecognizer::DNNRecognizer() {
}

DNNRecognizer::~DNNRecognizer() {
    clearDatabase();
}

bool DNNRecognizer::initialize(const std::string& modelPath) {
    try {
        fr = cv::FaceRecognizerSF::create(modelPath, "");
        
        if (fr.empty()) {
            std::cerr << "[SFace] ❌ 无法创建SFace识别器" << std::endl;
            isInitialized = false;
            return false;
        }
        
        isInitialized = true;
        std::cout << "[SFace] ✅ SFace模型加载成功: " << modelPath << std::endl;
        return true;
        
    } catch (const cv::Exception& e) {
        std::cerr << "[SFace] ❌ 加载异常: " << e.what() << std::endl;
        isInitialized = false;
        return false;
    }
}

bool DNNRecognizer::isModelLoaded() const {
    return isInitialized && !fr.empty();
}

// 核心方法：从原始图像 + YuNet检测行提取特征
// 参考代码的关键做法：直接传 faces.row(r) 给 alignCrop
// 这样 SFace 可以利用 YuNet 输出的5个关键点进行精确对齐
cv::Mat DNNRecognizer::extractFeature(const cv::Mat& originalImage, const cv::Mat& faceRow) {
    if (!isModelLoaded() || originalImage.empty() || faceRow.empty()) {
        return cv::Mat();
    }
    
    try {
        // 对齐和裁剪人脸图像（利用关键点信息）
        cv::Mat alignedFace;
        fr->alignCrop(originalImage, faceRow, alignedFace);
        
        if (alignedFace.empty()) {
            std::cerr << "[SFace] 人脸对齐失败" << std::endl;
            return cv::Mat();
        }
        
        // 提取128维特征向量
        cv::Mat feature;
        fr->feature(alignedFace, feature);
        
        if (feature.empty()) {
            std::cerr << "[SFace] 特征提取失败" << std::endl;
            return cv::Mat();
        }
        
        return feature.clone();
        
    } catch (const cv::Exception& e) {
        std::cerr << "[SFace] ❌ 特征提取异常: " << e.what() << std::endl;
        return cv::Mat();
    }
}

// 兼容接口：从已裁剪的人脸图像提取特征
// 用于注册时只有裁剪后的人脸图像的场景
cv::Mat DNNRecognizer::extractFeatureFromCropped(const cv::Mat& faceImage) {
    if (!isModelLoaded() || faceImage.empty()) {
        return cv::Mat();
    }
    
    try {
        // 对于已裁剪的人脸，直接提取特征（不经过alignCrop）
        cv::Mat feature;
        fr->feature(faceImage, feature);
        
        if (feature.empty()) {
            std::cerr << "[SFace] 特征提取失败" << std::endl;
            return cv::Mat();
        }
        
        return feature.clone();
        
    } catch (const cv::Exception& e) {
        std::cerr << "[SFace] ❌ 特征提取异常: " << e.what() << std::endl;
        return cv::Mat();
    }
}

// 使用 SFace 内置 match() 函数比对特征
// 参考代码的做法：直接用 fr->match(feature1, feature2)
// 默认使用余弦距离，返回值在0-1之间，越大越相似
double DNNRecognizer::match(const cv::Mat& feature1, const cv::Mat& feature2) {
    if (feature1.empty() || feature2.empty()) {
        return 0.0;
    }
    
    try {
        return fr->match(feature1, feature2, cv::FaceRecognizerSF::FR_COSINE);
    } catch (const cv::Exception& e) {
        std::cerr << "[SFace] ❌ 匹配异常: " << e.what() << std::endl;
        return 0.0;
    }
}

bool DNNRecognizer::registerEmployee(int id, const std::string& name, const cv::Mat& feature) {
    if (feature.empty()) {
        std::cerr << "[SFace] 注册失败：特征向量为空" << std::endl;
        return false;
    }
    
    database[id] = std::make_pair(name, feature.clone());
    
    std::cout << "[SFace] ✅ 注册成功: ID=" << id 
              << ", 姓名=" << name << std::endl;
    
    return true;
}

// 识别：在数据库中查找最佳匹配
// 参考代码的做法：遍历数据库，用 match() 计算相似度，超过阈值则返回
int DNNRecognizer::recognize(const cv::Mat& originalImage, const cv::Mat& faceRow,
                             double& confidence, double threshold) {
    if (database.empty()) {
        confidence = 0.0;
        return -1;
    }
    
    // 提取查询图像的特征向量
    cv::Mat queryFeature = extractFeature(originalImage, faceRow);
    
    if (queryFeature.empty()) {
        confidence = 0.0;
        return -1;
    }
    
    // 在数据库中搜索最佳匹配
    double bestScore = -1.0;
    int bestMatchId = -1;
    
    for (const auto& entry : database) {
        double score = match(queryFeature, entry.second.second);
        
        if (score > bestScore) {
            bestScore = score;
            bestMatchId = entry.first;
        }
    }
    
    confidence = bestScore;
    
    // 判断是否达到阈值
    if (bestScore > threshold && bestMatchId != -1) {
        std::cout << "[SFace] ✅ 识别成功: ID=" << bestMatchId
                  << ", 姓名=" << database[bestMatchId].first
                  << ", 相似度=" << bestScore << std::endl;
        return bestMatchId;
    } else {
        std::cout << "[SFace] ❌ 未识别: 最高相似度=" << bestScore 
                  << " (阈值=" << threshold << ")" << std::endl;
        return -1;
    }
}

void DNNRecognizer::removeEmployee(int id) {
    auto it = database.find(id);
    if (it != database.end()) {
        database.erase(it);
    }
}

void DNNRecognizer::clearDatabase() {
    database.clear();
}

size_t DNNRecognizer::getDatabaseSize() const {
    return database.size();
}