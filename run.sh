#!/bin/bash

# ============================================================
# FaceAttend - 启动脚本 (Ubuntu 20.04)
# 自动设置环境变量并启动程序
# 支持 Qt 和 OpenCV 自动检测
# ============================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

# ==================== 自动查找 Qt ====================
find_qt() {
    # 方法1: 环境变量
    if [ -n "$QTDIR" ] && [ -d "$QTDIR" ]; then
        echo "$QTDIR"
        return 0
    fi
    
    # 方法2: 常见路径
    QT_PATHS=(
        "/home/$USER/Qt5.14.2/5.14.2/gcc_64"
        "/home/$USER/Qt/5.14.2/gcc_64"
        "/opt/qt514"
        "/opt/qt5.14.2"
        "/usr/lib/qt5"
        "/usr/local/qt5"
    )
    
    for path in "${QT_PATHS[@]}"; do
        if [ -d "$path" ] && [ -f "$path/bin/qmake" ]; then
            echo "$path"
            return 0
        fi
    done
    
    # 方法3: which qmake
    QMAKE_PATH=$(which qmake 2>/dev/null || true)
    if [ -n "$QMAKE_PATH" ]; then
        dirname $(dirname $QMAKE_PATH)
        return 0
    fi
    
    return 1
}

# ==================== 自动查找 OpenCV ====================
find_opencv() {
    # 方法1: 环境变量
    if [ -n "$OPENCV_DIR" ] && [ -d "$OPENCV_DIR" ]; then
        echo "$OPENCV_DIR"
        return 0
    fi
    
    # 方法2: pkg-config
    if pkg-config --exists opencv4 2>/dev/null; then
        pkg-config --variable=prefix opencv4
        return 0
    elif pkg-config --exists opencv 2>/dev/null; then
        pkg-config --variable=prefix opencv
        return 0
    fi
    
    # 方法3: 常见路径
    OPENCV_PATHS=(
        "/usr/local"
        "/usr/local/lib/cmake/opencv4"
        "/usr/lib/x86_64-linux-gnu/cmake/opencv4"
        "/usr"
        "/opt/opencv"
    )
    
    for path in "${OPENCV_PATHS[@]}"; do
        if [ -d "$path" ] && ([ -f "$path/OpenCVConfig.cmake" ] || [ -f "$path/lib/cmake/opencv4/OpenCVConfig.cmake" ]); then
            echo "$path"
            return 0
        fi
    done
    
    return 1
}

# 查找 Qt 并设置环境
echo "=========================================="
echo "  FaceAttend - 人脸考勤系统"
echo "=========================================="

echo -e "${YELLOW}[*] 检测运行环境...${NC}"

QT_BASE=$(find_qt)

if [ $? -ne 0 ] || [ -z "$QT_BASE" ]; then
    echo -e "${RED}✗ 错误：找不到 Qt 安装！${NC}"
    echo ""
    echo "解决方案："
    echo "  1. 设置环境变量: export QTDIR=/你的/qt路径"
    echo "  2. 或使用: ./run.sh --qt-path /你的/qt路径"
    exit 1
fi

echo -e "${GREEN}✓ Qt 路径: $QT_BASE${NC}"

# 设置 Qt 环境变量
export QTDIR="$QT_BASE"
export PATH="$QT_BASE/bin:$PATH"
export LD_LIBRARY_PATH="$QT_BASE/lib:$LD_LIBRARY_PATH"
export QT_PLUGIN_PATH="$QT_BASE/plugins"
export QML2_IMPORT_PATH="$QT_BASE/qml"

# 查找 OpenCV（可选，用于显示信息）
OPENCV_BASE=$(find_opencv)
if [ $? -eq 0 ] && [ -n "$OPENCV_BASE" ]; then
    echo -e "${GREEN}✓ OpenCV 路径: $OPENCV_BASE${NC}"
    
    # 如果是自定义路径，添加到库搜索路径
    if [ "$OPENCV_BASE" != "/usr" ]; then
        export OPENCV_DIR="$OPENCV_BASE"
        export LD_LIBRARY_PATH="${OPENCV_BASE}/lib:${LD_LIBRARY_PATH}"
    fi
else
    echo -e "${YELLOW}⚠ 未检测到自定义 OpenCV，使用系统默认安装${NC}"
fi

# 切换到包含可执行文件的目录
cd "$SCRIPT_DIR/build"

# 检查可执行文件是否存在
if [ ! -f "./FaceAttend" ]; then
    echo -e "${RED}错误：找不到可执行文件 FaceAttend${NC}"
    echo ""
    echo "请先运行编译脚本："
    echo "  cd $SCRIPT_DIR"
    echo "  ./build.sh"
    exit 1
fi

echo ""
echo -e "${CYAN}启动 FaceAttend...${NC}"

exec ./FaceAttend "$@"
