#!/bin/bash

# ============================================================
# 人脸考勤系统 - Ubuntu 20.04 环境配置脚本
# Qt 5.14.2 + OpenCV 4.5.4+
# 使用 YuNet (检测) + SFace (识别) 深度学习模型
# ============================================================

set -e  # 遇到错误立即退出

echo "=========================================="
echo "  人脸考勤系统 - 环境配置工具"
echo "  Ubuntu 20.04 + Qt 5.14.2 + OpenCV 4.5.4+"
echo "  模型: YuNet + SFace"
echo "=========================================="
echo ""

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${GREEN}[✓]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[!]${NC} $1"
}

print_error() {
    echo -e "${RED}[✗]${NC} $1"
}

print_info() {
    echo -e "${CYAN}[i]${NC} $1"
}

# ==================== 步骤 1：更新系统包 ====================
echo "步骤 1/6: 更新系统包列表..."
sudo apt-get update -y
print_status "系统包列表已更新"

# ==================== 步骤 2：安装基础依赖 ====================
echo ""
echo "步骤 2/6: 安装编译工具和基础依赖..."
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libpng-dev \
    libjpeg-dev \
    libtiff-dev \
    libavcodec-dev \
    libavformat-dev \
    libswscale-dev \
    libv4l-dev \
    libxvidcore-dev \
    libx264-dev \
    libgtk-3-dev \
    libatlas-base-dev \
    gfortran \
    python3-dev \
    wget \
    unzip

print_status "基础依赖安装完成"

# ==================== 步骤 3：检查并安装 Qt 5.14.2 ====================
echo ""
echo "步骤 3/6: 检查 Qt 5.14.2 安装状态..."

if [ -d "/opt/qt514" ]; then
    print_status "Qt 5.14.2 已安装在 /opt/qt514"
else
    print_warning "未检测到 Qt 5.14.2，开始下载安装..."
    
    # 下载 Qt 5.14.2 在线安装器（如果不存在）
    if [ ! -f "qt-unified-linux-x64-online.run" ]; then
        print_warning "正在下载 Qt 安装器..."
        wget -O qt-unified-linux-x64-online.run \
            https://download.qt.io/official_releases/online_installers/qt-unified-linux-x64-online.run || {
            print_error "无法下载 Qt 安装器！"
            print_error "请手动下载：https://www.qt.io/download-qt-installer"
            exit 1
        }
    fi
    
    chmod +x qt-unified-linux-x64-online.run
    
    print_warning "请运行以下命令手动安装 Qt 5.14.2："
    echo ""
    echo "  sudo ./qt-unified-linux-x64-online.run"
    echo ""
    print_warning "安装时请注意："
    echo "  1. 登录 Qt 账号（可免费注册）"
    echo "  2. 选择自定义安装"
    echo "  3. 安装路径设置为 /opt/qt514"
    echo "  4. 勾选 Qt 5.14.2 (GCC 64-bit)"
    echo "  5. 勾选 Qt Creator（可选）"
    echo ""
    
    read -p "按回车键继续（确保已安装 Qt 5.14.2）..."
fi

# 设置 Qt 环境变量
export PATH=/opt/qt514/bin:$PATH
export QTDIR=/opt/qt514
export LD_LIBRARY_PATH=/opt/qt514/lib:$LD_LIBRARY_PATH

print_status "Qt 环境变量已设置"

# ==================== 步骤 4：安装 OpenCV 4.5.4+ ====================
echo ""
echo "步骤 4/6: 检查 OpenCV 安装状态..."

if pkg-config --modversion opencv4 >/dev/null 2>&1; then
    OPENCV_VERSION=$(pkg-config --modversion opencv4)
    
    # 版本检查：需要 4.5.4+ 才支持 YuNet 和 SFace
    IFS='.' read -ra VER <<< "$OPENCV_VERSION"
    MAJOR=${VER[0]}
    MINOR=${VER[1]}
    PATCH=${VER[2]:-0}
    
    if [ "$MAJOR" -gt 4 ] || { [ "$MAJOR" -eq 4 ] && [ "$MINOR" -gt 5 ]; } || 
       { [ "$MAJOR" -eq 4 ] && [ "$MINOR" -eq 5 ] && [ "$PATCH" -ge 4 ]; }; then
        print_status "OpenCV $OPENCV_VERSION 已安装（满足要求：>= 4.5.4）"
        print_info "支持 YuNet 和 SFace 深度学习模型 ✅"
    else
        print_warning "OpenCV $OPENCV_VERSION 版本过低！"
        print_warning "需要 OpenCV >= 4.5.4 才能使用 YuNet 和 SFace"
        print_warning "请从源码编译 OpenCV 或升级到更高版本"
        print_info "参考: https://docs.opencv.org/4.x/d7/d9f/tutorial_linux_install.html"
        
        read -p "是否继续？（可能无法使用深度学习功能）(y/n) " -n 1 -r
        echo ""
        if [[ ! $REPLY =~ ^[Yy]$ ]]; then
            exit 1
        fi
    fi
elif pkg-config --modversion opencv >/dev/null 2>&1; then
    OPENCV_VERSION=$(pkg-config --modversion opencv)
    print_warning "OpenCV $OPENCV_VERSION 已安装（旧版命名）"
    print_warning "请确认版本 >= 4.5.4 以支持深度学习功能"
else
    print_warning "未检测到 OpenCV，使用 apt 安装..."
    
    sudo apt-get install -y \
        libopencv-dev \
        python3-opencv
    
    print_status "OpenCV 已通过 apt 安装"
    print_warning "注意：apt 版本可能不支持 YuNet/SFace，建议从源码编译 4.5.4+"
fi

# ==================== 步骤 5：创建必要目录 ====================
echo ""
echo "步骤 5/6: 创建项目目录结构..."

mkdir -p models faces photos build

print_status "目录已创建：models/, faces/, photos/, build/"

# ==================== 步骤 6：检查并下载 ONNX 深度学习模型 ====================
echo ""
echo "步骤 6/6: 检查深度学习模型..."

MODELS_OK=true

# 检查 YuNet 人脸检测模型
YUNET_MODEL="models/yunet.onnx"
if [ -f "$YUNET_MODEL" ]; then
    print_status "YuNet 检测模型已存在: $YUNET_MODEL"
else
    MODELS_OK=false
    print_warning "未找到 YuNet 检测模型"
fi

# 检查 SFace 人脸识别模型
SFACE_MODEL="models/face_recognizer_fast.onnx"
if [ -f "$SFACE_MODEL" ]; then
    print_status "SFace 识别模型已存在: $SFACE_MODEL"
else
    MODELS_OK=false
    print_warning "未找到 SFace 识别模型"
fi

# 如果模型不完整，提示下载
if [ "$MODELS_OK" = false ]; then
    echo ""
    print_info "需要下载深度学习模型文件："
    echo ""
    echo "  📦 模型文件列表："
    echo "     1. yunet.onnx (~338KB) - 人脸检测器"
    echo "     2. face_recognizer_fast.onnx (~36.9MB) - SFace识别器"
    echo ""
    echo "  📥 下载地址（OpenCV 官方 Zoo）："
    echo ""
    echo "  ┌─ YuNet (人脸检测)："
    echo "  │  https://github.com/opencv/opencv_zoo/tree/master/models/face_detection_yunet"
    echo "  │  直接下载链接："
    echo "  │  https://github.com/opencv/opencv_zoo/raw/master/models/face_detection_yunet/face_detection_yunet_2022mar.onnx"
    echo ""
    echo "  └─ SFace (人脸识别)："
    echo "     https://github.com/opencv/opencv_zoo/tree/master/models/face_recognition_sface"
    echo "     直接下载链接："
    echo "     https://github.com/opencv/opencv_zoo/raw/master/models/face_recognition_sface/face_recognition_sface_2021dec.onnx"
    echo ""
    echo "  📁 下载后请重命名为："
    echo "     • face_detection_yunet_2022mar.onnx → yunet.onnx"
    echo "     • face_recognition_sface_2021dec.onnx → face_recognizer_fast.onnx"
    echo "  并放置到 models/ 目录下"
    echo ""
    
    read -p "模型文件已准备好？按回车继续 (或 Ctrl+C 取消)..."
    
    # 再次检查
    if [ ! -f "$YUNET_MODEL" ] || [ ! -f "$SFACE_MODEL" ]; then
        print_error "模型文件仍然缺失！程序可能无法正常运行"
        exit 1
    fi
fi

# ==================== 完成 ====================
echo ""
echo "=========================================="
echo -e "${GREEN}[✓] 环境配置完成！${NC}"
echo "=========================================="
echo ""
echo "🎯 技术栈："
echo "  • 框架: Qt 5.14.2"
echo "  • 视觉库: OpenCV 4.5.4+"
echo "  • 人脸检测: YuNet (深度学习)"
echo "  • 人脸识别: SFace (深度学习, LFW 99.60%)"
echo ""
echo "下一步操作："
echo ""
echo "  1. 进入项目目录："
echo "     cd $(pwd)"
echo ""
echo "  2. 创建编译目录并构建项目："
echo "     mkdir -p build && cd build"
echo "     cmake .. -DCMAKE_PREFIX_PATH=/opt/qt514"
echo "     make -j$(nproc)"
echo ""
echo "  3. 运行程序："
echo "     export LD_LIBRARY_PATH=/opt/qt514/lib:\$LD_LIBRARY_PATH"
echo "     ./run.sh"
echo ""
echo "或者直接运行一键编译脚本："
echo "  ./build.sh"
echo ""