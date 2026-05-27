#!/bin/bash

# ============================================================
# 人脸考勤系统 - Ubuntu 20.04 环境配置脚本
# Qt 5.14.2 + OpenCV 4.x
# ============================================================

set -e  # 遇到错误立即退出

echo "=========================================="
echo "  人脸考勤系统 - 环境配置工具"
echo "  Ubuntu 20.04 + Qt 5.14.2 + OpenCV"
echo "=========================================="
echo ""

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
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

# ==================== 步骤 4：安装 OpenCV ====================
echo ""
echo "步骤 4/6: 检查 OpenCV 安装状态..."

if pkg-config --modversion opencv4 >/dev/null 2>&1; then
    OPENCV_VERSION=$(pkg-config --modversion opencv4)
    print_status "OpenCV $OPENCV_VERSION 已安装"
elif pkg-config --modversion opencv >/dev/null 2>&1; then
    OPENCV_VERSION=$(pkg-config --modversion opencv)
    print_status "OpenCV $OPENCV_VERSION 已安装（旧版命名）"
else
    print_warning "未检测到 OpenCV，使用 apt 安装..."
    
    sudo apt-get install -y \
        libopencv-dev \
        python3-opencv
    
    print_status "OpenCV 已通过 apt 安装"
fi

# 检查 opencv_contrib（用于 face 模块）
echo ""
if [ -d "/usr/include/opencv4/opencv2/face" ] || [ -d "/usr/include/opencv2/face" ]; then
    print_status "OpenCV face 模块已找到"
else
    print_warning "未找到 OpenCV face 模块（LBPHFaceRecognizer）"
    print_warning "你可能需要从源码编译带 contrib 的 OpenCV"
    print_warning "或者改用 EigenFace/FisherFace 识别算法"
    echo ""
    read -p "是否继续？(y/n) " -n 1 -r
    echo ""
    if [[ ! $REPLY =~ ^[Yy]$ ]]; then
        exit 1
    fi
fi

# ==================== 步骤 5：创建必要目录 ====================
echo ""
echo "步骤 5/6: 创建项目目录结构..."

mkdir -p faces photos build

print_status "目录已创建：faces/, photos/, build/"

# ==================== 步骤 6：验证级联分类器文件 ====================
echo ""
echo "步骤 6/6: 检查 Haar 级联分类器文件..."

CASCADE_FOUND=false
CASCADE_PATHS=(
    "/usr/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml"
    "/usr/share/opencv/haarcascades/haarcascade_frontalface_alt.xml"
    "/usr/local/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml"
)

for path in "${CASCADE_PATHS[@]}"; do
    if [ -f "$path" ]; then
        CASCADE_FOUND=true
        print_status "找到级联分类器：$path"
        
        # 创建符号链接到项目目录（可选）
        ln -sf "$path" "./haarcascade_frontalface_alt.xml" 2>/dev/null || true
        break
    fi
done

if [ "$CASCADE_FOUND" = false ]; then
    print_error "未找到 haarcascade_frontalface_alt.xml 文件！"
    print_error "请运行以下命令下载："
    echo ""
    echo "  wget https://raw.githubusercontent.com/opencv/opencv/master/data/haarcascades/haarcascade_frontalface_alt.xml"
    echo ""
    exit 1
fi

# ==================== 完成 ====================
echo ""
echo "=========================================="
echo -e "${GREEN}[✓] 环境配置完成！${NC}"
echo "=========================================="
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
echo "     ./FaceAttendanceSystem"
echo ""
echo "或者直接运行一键编译脚本："
echo "  ./build.sh"
echo ""
