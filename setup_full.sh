#!/bin/bash

# ============================================================
# FaceAttend - 完整环境安装脚本 (Ubuntu 20.04)
# 适用于：未安装 Qt 和 OpenCV 的用户
# 自动安装：Qt 5.14.2 + OpenCV 4.5.4+ + 所有依赖
# 深度学习模型: YuNet (检测) + SFace (识别)
# ============================================================

set -e

echo "=========================================="
echo "  FaceAttend - 完整环境安装工具"
echo "  Ubuntu 20.04"
echo "  模型: YuNet + SFace"
echo "=========================================="
echo ""

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

print_ok() { echo -e "${GREEN}[✓]${NC} $1"; }
print_warn() { echo -e "${YELLOW}[!]${NC} $1"; }
print_err() { echo -e "${RED}[✗]${NC} $1"; }
print_info() { echo -e "${CYAN}[i]${NC} $1"; }

# ==================== 步骤 1: 系统更新 ====================
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "步骤 1/6: 更新系统包"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
sudo apt-get update -y
sudo apt-get upgrade -y
print_ok "系统已更新"

# ==================== 步骤 2: 安装基础依赖 ====================
echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "步骤 2/6: 安装编译工具和基础依赖"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

sudo apt-get install -y \
    build-essential cmake git pkg-config \
    libpng-dev libjpeg-dev libtiff-dev \
    libavcodec-dev libavformat-dev libswscale-dev \
    libv4l-dev libxvidcore-dev libx264-dev \
    libgtk-3-dev libatlas-base-dev gfortran \
    python3-dev wget unzip yasm \
    fonts-wqy-zenhei

print_ok "基础依赖安装完成"

# ==================== 步骤 3: 安装 Qt 5.14.2 ====================
echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "步骤 3/6: 安装 Qt 5.14.2"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

QT_INSTALL_DIR="$HOME/Qt5.14.2"

if [ -d "$QT_INSTALL_DIR/5.14.2/gcc_64" ]; then
    print_ok "Qt 5.14.2 已安装在 $QT_INSTALL_DIR"
else
    print_warn "正在下载 Qt 在线安装器..."
    
    # 尝试多个下载源
    QT_INSTALLER_URLS=(
        "https://download.qt.io/official_releases/online_installers/qt-unified-linux-x64-online.run"
        "https://mirrors.tuna.tsinghua.edu.cn/qt/official_releases/online_installers/qt-unified-linux-x64-online.run"
        "https://mirror.tuna.tsinghua.edu.cn/qt/official_releases/online_installers/qt-unified-linux-x64-online.run"
    )
    
    DOWNLOADED=false
    
    for url in "${QT_INSTALLER_URLS[@]}"; do
        if wget --timeout=30 --tries=3 -O qt-installer.run "$url" 2>/dev/null; then
            DOWNLOADED=true
            break
        fi
    done
    
    if [ "$DOWNLOADED" = false ]; then
        print_err "无法自动下载 Qt 安装器！"
        echo ""
        echo "请手动执行以下操作："
        echo ""
        echo "1. 浏览器打开: https://www.qt.io/download-qt-installer"
        echo "2. 下载 'qt-unified-linux-x64-online.run'"
        echo "3. 运行: chmod +x qt-installer.run && sudo ./qt-installer.run"
        echo "4. 安装时选择:"
        echo "   • 自定义安装"
        echo "   • 路径设置为: $QT_INSTALL_DIR"
        echo "   • 勾选组件: Qt 5.14.2 → Desktop gcc 64-bit"
        echo ""
        
        read -p "按回车键继续（假设您已完成手动安装）..." 
    else
        chmod +x qt-installer.run
        
        echo ""
        print_warn "Qt 安装器已下载，现在启动图形界面安装..."
        echo ""
        echo "⚠️  重要提示："
        echo "  1. 登录 Qt 账号（可免费注册 https://account.qt.io）"
        echo "  2. 选择 Custom Installation（自定义安装）"
        echo "  3. 安装路径必须设置为: $QT_INSTALL_DIR"
        echo "  4. 勾选以下组件:"
        echo "     ☑ Qt 5.14.2"
        echo "       └─ Desktop gcc 64-bit"
        echo "     ☑ Qt Creator（可选）"
        echo "     ☑ Qt Tools"
        echo "       └─ CMake"
        echo ""
        
        read -p "准备好后按回车启动安装器..."
        
        # 启动安装器
        ./qt-installer.run || true
        
        # 清理安装器文件
        rm -f qt-installer.run
    fi
    
    # 验证安装
    if [ ! -d "$QT_INSTALL_DIR/5.14.2/gcc_64/bin" ]; then
        print_err "Qt 安装失败或路径不正确！"
        print_err "请确保 Qt 已正确安装到 $QT_INSTALL_DIR"
        exit 1
    fi
    
    print_ok "Qt 5.14.2 安装完成"
fi

# 设置 Qt 环境变量（临时）
export QTDIR="$QT_INSTALL_DIR/5.14.2/gcc_64"
export PATH="$QTDIR/bin:$PATH"
export LD_LIBRARY_PATH="$QTDIR/lib:$LD_LIBRARY_PATH"

# ==================== 步骤 4: 安装 OpenCV 4.5.4+ ====================
echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "步骤 4/6: 安装 OpenCV"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

if pkg-config --exists opencv4 2>/dev/null || pkg-config --exists opencv 2>/dev/null; then
    OPENCV_VER=$(pkg-config --modversion opencv4 2>/dev/null || pkg-config --modversion opencv)
    
    # 版本检查
    IFS='.' read -ra VER <<< "$OPENCV_VER"
    MAJOR=${VER[0]}
    MINOR=${VER[1]}
    PATCH=${VER[2]:-0}
    
    if [ "$MAJOR" -gt 4 ] || { [ "$MAJOR" -eq 4 ] && [ "$MINOR" -gt 5 ]; } || 
       { [ "$MAJOR" -eq 4 ] && [ "$MINOR" -eq 5 ] && [ "$PATCH" -ge 4 ]; }; then
        print_ok "OpenCV $OPENCV_VER 已安装（满足要求：>= 4.5.4）"
        print_info "支持 YuNet 和 SFace 深度学习模型 ✅"
    else
        print_warn "OpenCV $OPENCV_VER 版本过低！需要 >= 4.5.4"
        print_warn "建议从源码编译 OpenCV 4.5.4+"
        print_info "参考: https://docs.opencv.org/4.x/d7/d9f/tutorial_linux_install.html"
    fi
else
    print_warn "使用 apt 安装 OpenCV..."
    
    sudo apt-get install -y libopencv-dev python3-opencv
    
    OPENCV_VER=$(pkg-config --modversion opencv 2>/dev/null || echo "unknown")
    print_ok "OpenCV $OPENCV_VER 已通过 apt 安装"
    print_warning "注意：apt 版本可能不支持 YuNet/SFace"
fi

# ==================== 步骤 5: 创建目录和检查模型 ====================
echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "步骤 5/6: 准备项目文件和深度学习模型"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

mkdir -p models faces photos build

print_ok "目录已创建: models/, faces/, photos/, build/"

# 检查深度学习模型
MODELS_READY=true

YUNET_MODEL="models/yunet.onnx"
SFACE_MODEL="models/face_recognizer_fast.onnx"

if [ ! -f "$YUNET_MODEL" ]; then
    MODELS_READY=false
    print_warn "缺少 YuNet 人脸检测模型 ($YUNET_MODEL)"
fi

if [ ! -f "$SFACE_MODEL" ]; then
    MODELS_READY=false
    print_warn "缺少 SFace 人脸识别模型 ($SFACE_MODEL)"
fi

if [ "$MODELS_READY" = true ]; then
    print_ok "深度学习模型文件已就绪 ✅"
else
    echo ""
    print_info "📦 需要下载深度学习模型："
    echo ""
    echo "  1️⃣  YuNet (人脸检测, ~338KB)"
    echo "      下载: https://github.com/opencv/opencv_zoo/raw/master/models/face_detection_yunet/face_detection_yunet_2022mar.onnx"
    echo "      重命名为: yunet.onnx"
    echo ""
    echo "  2️⃣  SFace (人脸识别, ~36.9MB)"
    echo "      下载: https://github.com/opencv/opencv_zoo/raw/master/models/face_recognition_sface/face_recognition_sface_2021dec.onnx"
    echo "      重命名为: face_recognizer_fast.onnx"
    echo ""
    echo "  📁 放置位置: models/ 目录"
    echo ""
    
    read -p "模型已准备好？(y/n) " -n 1 -r
    echo ""
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        # 再次验证
        if [ ! -f "$YUNET_MODEL" ] || [ ! -f "$SFACE_MODEL" ]; then
            print_err "模型文件仍缺失！程序可能无法正常运行"
            exit 1
        else
            print_ok "模型验证通过 ✅"
        fi
    else
        print_warn "跳过模型检查（稍后需手动配置）"
    fi
fi

# ==================== 步骤 6: 编译项目 ====================
echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "步骤 6/6: 编译 FaceAttend"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"

chmod +x build.sh run.sh

print_ok "运行编译脚本..."

./build.sh

echo ""
echo "=========================================="
echo -e "${GREEN}[✓] 全部完成！${NC}"
echo "=========================================="
echo ""
echo "🎉 环境配置和编译都已成功！"
echo ""
echo "🎯 技术栈："
echo "   • Qt 5.14.2"
echo "   • OpenCV $(pkg-config --modversion opencv4 2>/dev/null || pkg-config --modversion opencv 2>/dev/null || echo '未知')"
echo "   • YuNet (人脸检测)"
echo "   • SFace (人脸识别, LFW 99.60%)"
echo ""
echo "下一步："
echo "  运行程序: ${GREEN}./run.sh${NC}"
echo ""