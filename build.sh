#!/bin/bash

# ============================================================
# FaceAttend - 自动编译脚本 (Ubuntu 20.04)
# Qt 5.14.2 + OpenCV 4.x
# 支持自动检测 Qt 安装路径
# ============================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

echo -e "${BLUE}"
echo "╔══════════════════════════════════════╗"
echo "║     FaceAttend - 自动编译脚本        ║"
echo "║     Ubuntu 20.04 + Qt 5.14.2         ║"
echo "╚══════════════════════════════════════╝"
echo -e "${NC}"

# ==================== 自动查找 Qt ====================
find_qt() {
    echo -e "${YELLOW}[*] 查找 Qt 5.14.2...${NC}"
    
    # 方法1: 使用环境变量
    if [ -n "$QTDIR" ] && [ -d "$QTDIR" ]; then
        QT_BASE="$QTDIR"
        echo -e "${GREEN}✓ 通过 QTDIR 环境变量找到: $QT_BASE${NC}"
        return 0
    fi
    
    # 方法2: 常见安装路径列表（按优先级排序）
    QT_PATHS=(
        "/home/$USER/Qt5.14.2/5.14.2/gcc_64"      # 用户主目录安装（官方安装器默认）
        "/home/$USER/Qt/5.14.2/gcc_64"             # 另一种常见路径
        "/opt/qt514"                                # /opt 安装
        "/opt/qt5.14.2"                             # 带版本号的 opt 安装
        "/usr/lib/qt5"                              # 系统级 apt 安装
        "/usr/local/qt5"                            # 本地编译安装
    )
    
    for path in "${QT_PATHS[@]}"; do
        if [ -d "$path" ] && [ -f "$path/bin/qmake" ]; then
            QT_BASE="$path"
            echo -e "${GREEN}✓ 找到 Qt 安装: $QT_BASE${NC}"
            return 0
        fi
    done
    
    # 方法3: 使用 which/find 搜索 qmake
    QMAKE_PATH=$(which qmake 2>/dev/null || true)
    if [ -n "$QMAKE_PATH" ]; then
        QT_BASE=$(dirname $(dirname $QMAKE_PATH))
        QMAKE_VERSION=$($QMAKE_PATH --version 2>/dev/null | grep -oP '(?<=Qt version )\d+\.\d+\.\d+' || echo "")
        
        if [[ "$QMAKE_VERSION" == 5.* ]]; then
            echo -e "${GREEN}✓ 通过 PATH 找到 Qt: $QT_BASE (版本: $QMAKE_VERSION)${NC}"
            return 0
        fi
    fi
    
    # 方法4: find 搜索（慢但全面）
    echo -e "${YELLOW}[*] 正在搜索系统中的 Qt 安装（可能需要几秒）...${NC}"
    FOUND_QT=$(find /home/$USER /opt /usr/local -maxdepth 5 -name "qmake" -type f 2>/dev/null | head -1 | head -1)
    
    if [ -n "$FOUND_QT" ]; then
        QT_BASE=$(dirname $(dirname $FOUND_QT))
        echo -e "${GREEN}✓ 通过文件搜索找到: $QT_BASE${NC}"
        return 0
    fi
    
    # 都找不到
    echo -e "${RED}✗ 错误：找不到 Qt 5.14.2！${NC}"
    echo ""
    echo -e "${YELLOW}请确认以下任一条件：${NC}"
    echo "  1. 已安装 Qt 5.14.2（或 5.x 版本）"
    echo "  2. 设置环境变量: export QTDIR=/你的/qt/路径"
    echo ""
    echo -e "${CYAN}常见安装位置：${NC}"
    echo "  • ~/Qt5.14.2/5.14.2/gcc_64  (官方安装器)"
    echo "  • /opt/qt514                  (手动安装)"
    echo "  • /usr/lib/qt5                (apt 安装)"
    echo ""
    echo -e "${YELLOW}或者运行完整安装脚本：${NC}"
    echo "  ./setup_full.sh   # 从零开始安装所有依赖"
    echo ""
    return 1
}

# 设置 Qt 环境变量
setup_qt_env() {
    export QTDIR="$QT_BASE"
    export PATH="$QT_BASE/bin:$PATH"
    export LD_LIBRARY_PATH="$QT_BASE/lib:$LD_LIBRARY_PATH"
    export QT_PLUGIN_PATH="$QT_BASE/plugins"
    export QML2_IMPORT_PATH="$QT_BASE/qml"
}

# ==================== 自动查找 OpenCV ====================
find_opencv() {
    echo -e "${YELLOW}[*] 查找 OpenCV...${NC}"
    
    # 方法1: 使用环境变量
    if [ -n "$OPENCV_DIR" ] && [ -d "$OPENCV_DIR" ]; then
        OPENCV_BASE="$OPENCV_DIR"
        echo -e "${GREEN}✓ 通过 OPENCV_DIR 环境变量找到: $OPENCV_BASE${NC}"
        
        # 尝试获取版本
        if [ -f "$OPENCV_BASE/OpenCVConfig.cmake" ] || [ -f "$OPENCV_BASE/lib/cmake/opencv4/OpenCVConfig.cmake" ]; then
            OPENCV_VERSION=$(grep -oP 'OpenCV_VERSION\s+\K[^"]+' "$OPENCV_BASE/OpenCVConfig.cmake" 2>/dev/null || \
                           grep -oP 'OpenCV_VERSION\s+\K[^"]+' "$OPENCV_BASE/lib/cmake/opencv4/OpenCVConfig.cmake" 2>/dev/null || echo "unknown")
            echo -e "${GREEN}  版本: $OPENCV_VERSION${NC}"
        fi
        return 0
    fi
    
    # 方法2: 使用 pkg-config（最常用）
    if pkg-config --exists opencv4 2>/dev/null; then
        OPENCV_VERSION=$(pkg-config --modversion opencv4)
        OPENCV_BASE=$(pkg-config --variable=prefix opencv4)
        echo -e "${GREEN}✓ 通过 pkg-config 找到 OpenCV $OPENCV_VERSION (opencv4)${NC}"
        return 0
    elif pkg-config --exists opencv 2>/dev/null; then
        OPENCV_VERSION=$(pkg-config --modversion opencv)
        OPENCV_BASE=$(pkg-config --variable=prefix opencv)
        echo -e "${GREEN}✓ 通过 pkg-config 找到 OpenCV $OPENCV_VERSION (旧版命名)${NC}"
        return 0
    fi
    
    # 方法3: 常见安装路径列表
    OPENCV_PATHS=(
        "/usr/local"                    # 源码编译默认位置
        "/usr/local/lib/cmake/opencv4"  # Ubuntu 源码编译常见位置
        "/usr"                          # apt 安装
        "/usr/lib/x86_64-linux-gnu/cmake/opencv4"
        "/opt/opencv"                   # 手动 /opt 安装
        "/home/$USER/opencv/build"      # 用户主目录编译
        "/home/$USER/.local"            # 用户本地安装
    )
    
    for path in "${OPENCV_PATHS[@]}"; do
        if [ -d "$path" ]; then
            # 检查是否存在 OpenCV 配置文件
            if [ -f "$path/OpenCVConfig.cmake" ] || \
               [ -f "$path/lib/cmake/opencv4/OpenCVConfig.cmake" ] || \
               [ -f "$path/lib/cmake/OpenCV/OpenCVConfig.cmake" ] || \
               [ -f "$path/share/OpenCV/OpenCVConfig.cmake" ]; then
                
                OPENCV_BASE="$path"
                
                # 提取版本号
                for config_file in \
                    "$path/OpenCVConfig.cmake" \
                    "$path/lib/cmake/opencv4/OpenCVConfig.cmake" \
                    "$path/lib/cmake/OpenCV/OpenCVConfig.cmake" \
                    "$path/share/OpenCV/OpenCVConfig.cmake"; do
                    if [ -f "$config_file" ]; then
                        OPENCV_VERSION=$(grep -oP 'OpenCV_VERSION\s+\K[^"]+' "$config_file" 2>/dev/null || echo "unknown")
                        break
                    fi
                done
                
                echo -e "${GREEN}✓ 在常见路径找到 OpenCV: $OPENCV_BASE (版本: ${OPENCV_VERSION:-unknown})${NC}"
                return 0
            fi
        fi
    done
    
    # 方法4: 使用 cmake --find-package 测试
    if command -v cmake &> /dev/null; then
        CMAKE_TEST=$(cmake --find-package -DNAME=OpenCV -DCOMPILER_ID=GCC -DLANGUAGE=CXX -DMODE=COMPILE 2>/dev/null | grep -v "^--" | head -1)
        if [ -n "$CMAKE_TEST" ] && [ "$CMAKE_TEST" != "" ]; then
            # cmake 能找到，说明系统中存在 OpenCV
            # 尝试通过 locate 或 find 定位
            OPEN_CV_CONFIG=$(find /usr/local /usr /opt -maxdepth 6 -name "OpenCVConfig.cmake" 2>/dev/null | head -1)
            
            if [ -n "$OPEN_CV_CONFIG" ]; then
                OPENCV_BASE=$(dirname $(dirname "$OPEN_CV_CONFIG"))
                OPENCV_VERSION=$(grep -oP 'OpenCV_VERSION\s+\K[^"]+' "$OPEN_CV_CONFIG" 2>/dev/null || echo "unknown")
                echo -e "${GREEN}✓ 通过 CMake 找到 OpenCV: $OPENCV_BASE (${OPENCV_VERSION})${NC}"
                return 0
            fi
        fi
    fi
    
    # 方法5: find 搜索（慢但最全面）
    echo -e "${YELLOW}[*] 正在搜索系统中的 OpenCV 安装（可能需要几秒）...${NC}"
    
    FOUND_OPENCV=$(find /usr/local /usr /opt /home/$USER -maxdepth 6 \
        \( -name "OpenCVConfig.cmake" -o -name "opencv.pc" \) \
        -type f 2>/dev/null | head -1)
    
    if [ -n "$FOUND_OPENCV" ]; then
        OPENCV_BASE=$(dirname $(dirname "$FOUND_OPENCV"))
        
        # 获取版本
        if [[ "$FOUND_OPENCV" == *"OpenCVConfig.cmake"* ]]; then
            OPENCV_VERSION=$(grep -oP 'OpenCV_VERSION\s+\K[^"]+' "$FOUND_OPENCV" 2>/dev/null || echo "unknown")
        else
            OPENCV_VERSION=$(pkg-config --modversion $(basename $FOUND_OPENCV .pc) 2>/dev/null || echo "unknown")
        fi
        
        echo -e "${GREEN}✓ 通过文件搜索找到: $OPENCV_BASE (版本: $OPENCV_VERSION)${NC}"
        return 0
    fi
    
    # 都找不到
    echo -e "${RED}✗ 错误：找不到 OpenCV！${NC}"
    echo ""
    echo -e "${YELLOW}请确认以下任一条件：${NC}"
    echo "  1. 已安装 OpenCV 4.x（或 3.x 版本）"
    echo ""
    echo -e "${CYAN}快速安装方法：${NC}"
    echo "  sudo apt-get install libopencv-dev python3-opencv"
    echo ""
    echo -e "${CYAN}或者设置环境变量指定自定义安装位置：${NC}"
    echo "  export OPENCV_DIR=/你的/opencv/路径"
    echo ""
    echo -e "${YELLOW}常见安装位置：${NC}"
    echo "  • /usr/local              (源码编译默认)"
    echo "  • /usr                    (apt 安装)"
    echo "  • /opt/opencv             (手动安装)"
    echo ""
    return 1
}

# 设置 OpenCV 环境变量（如果需要）
setup_opencv_env() {
    if [ -n "$OPENCV_BASE" ]; then
        export OpenCV_DIR="$OPENCV_BASE"
        # 如果是源码编译的，可能需要添加到库路径
        if [ -d "$OPENCV_BASE/lib" ] || [ -d "$OPENCV_BASE/lib64" ]; then
            export LD_LIBRARY_PATH="${OPENCV_BASE}:${OPENCV_BASE}/lib:${OPENCV_BASE}/lib64:$LD_LIBRARY_PATH"
        fi
    fi
}

# 检查 OpenCV（保留原函数作为后备）
check_opencv() {
    # 使用新的查找函数
    if ! find_opencv; then
        return 1
    fi
    
    setup_opencv_env
    return 0
}

# 清理旧构建
clean_build() {
    echo ""
    echo -e "${YELLOW}[*] 清理旧的编译文件...${NC}"

    if [ -d "build/faces" ] || [ -d "build/photos" ] || [ -f "build/attendance.db" ] || [ -f "build/face_model.yml" ]; then
        echo -e "${CYAN}[*] 检测到 build/ 中存在旧版数据文件，正在迁移至项目根目录...${NC}"
        
        [ -f "build/attendance.db" ] && cp -nf "build/attendance.db" "./attendance.db" && echo -e "${GREEN}  ✓ 迁移 attendance.db${NC}"
        [ -f "build/face_model.yml" ] && cp -nf "build/face_model.yml" "./face_model.yml" && echo -e "${GREEN}  ✓ 迁移 face_model.yml${NC}"
        
        if [ -d "build/faces" ] && [ "$(ls -A build/faces 2>/dev/null)" ]; then
            mkdir -p faces
            cp -rn build/faces/* ./faces/ 2>/dev/null
            echo -e "${GREEN}  ✓ 迁移 faces/ 目录${NC}"
        fi
        
        if [ -d "build/photos" ] && [ "$(ls -A build/photos 2>/dev/null)" ]; then
            mkdir -p photos
            cp -rn build/photos/* ./photos/ 2>/dev/null
            echo -e "${GREEN}  ✓ 迁移 photos/ 目录${NC}"
        fi
        
        echo -e "${GREEN}✓ 数据迁移完成${NC}"
    fi

    rm -rf build/*
    mkdir -p build
    echo -e "${GREEN}✓ 清理完成${NC}"
}

# CMake 配置
cmake_configure() {
    echo ""
    echo -e "${YELLOW}[*] 运行 CMake 配置...${NC}"
    cd build
    
    # 构建 CMake 命令
    CMAKE_CMD="cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_PREFIX_PATH=\"$QT_BASE\" \
        -DQt5_DIR=\"$QT_BASE/lib/cmake/Qt5\" \
        -DCMAKE_CXX_STANDARD=14 \
        -G \"Unix Makefiles\""
    
    # 如果找到了 OpenCV 自定义路径，添加到 CMake
    if [ -n "$OPENCV_BASE" ] && [ "$OPENCV_BASE" != "/usr" ]; then
        CMAKE_CMD="$CMAKE_CMD \
            -DOpenCV_DIR=\"$OPENCV_BASE\""
        echo -e "${CYAN}  使用自定义 OpenCV 路径: $OPENCV_BASE${NC}"
    fi
    
    eval $CMAKE_CMD
    
    if [ $? -ne 0 ]; then
        echo -e "${RED}✗ CMake 配置失败！${NC}"
        echo ""
        echo -e "${YELLOW}可能的原因和解决方案：${NC}"
        echo "  1. Qt 路径不正确 → 手动指定: ./build.sh --qt-path /你的/qt路径"
        echo "  2. OpenCV 路径不正确 → 手动指定: ./build.sh --opencv-path /你的/opencv路径"
        echo "  3. 缺少 Qt 模块 → 确保安装了 Qt5Core, Qt5Widgets, Qt5Sql"
        echo "  4. 缺少 OpenCV 模块 → sudo apt-get install libopencv-dev"
        echo ""
        echo -e "${CYAN}调试命令：${NC}"
        echo "  export OPENCV_DIR=/你的/opencv路径 && ./build.sh"
        exit 1
    fi
    
    echo -e "${GREEN}✓ CMake 配置成功${NC}"
    cd ..
}

# 编译项目
build_project() {
    echo ""
    echo -e "${YELLOW}[*] 开始编译（使用 $(nproc) 个 CPU 核心）...${NC}"
    cd build
    
    make -j$(nproc)
    
    if [ $? -ne 0 ]; then
        echo -e "${RED}✗ 编译失败！${NC}"
        echo -e "${RED}请检查上面的错误信息${NC}"
        cd ..
        exit 1
    fi
    
    cd ..
    echo -e "${GREEN}✓ 编译成功！${NC}"
}

# 显示结果
show_result() {
    EXECUTABLE="build/FaceAttend"
    
    if [ ! -f "$EXECUTABLE" ]; then
        echo -e "${RED}错误：未找到可执行文件${NC}"
        exit 1
    fi
    
    FILE_SIZE=$(ls -lh "$EXECUTABLE" | awk '{print $5}')
    
    echo ""
    echo -e "${GREEN}╔══════════════════════════════════════════╗${NC}"
    echo -e "${GREEN}║         ✅ 编译成功！                      ║${NC}"
    echo -e "${GREEN}╠══════════════════════════════════════════╣${NC}"
    echo -e "${GREEN}║  可执行文件: ${EXECUTABLE}               ${NC}"
    echo -e "${GREEN}║  文件大小:   ${FILE_SIZE}                  ${NC}"
    echo -e "${GREEN}║  Qt 版本:    $(qmake --version 2>/dev/null | grep -oP '\d+\.\d+\.\d+' | head -1)              ${NC}"
    echo -e "${GREEN}╚══════════════════════════════════════════╝${NC}"
    echo ""
    echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo -e "${CYAN}📋 运行程序:${NC}"
    echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo ""
    echo "  方式 1: 使用启动脚本（推荐）"
    echo "  ./run.sh"
    echo ""
    echo "  方式 2: 手动运行"
    echo "  cd build && \\"
    echo "  export LD_LIBRARY_PATH=$QT_BASE/lib:\$LD_LIBRARY_PATH && \\"
    echo "  ./FaceAttend"
    echo ""
    echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
}

# 主流程
main() {
    # 解析命令行参数
    case "${1:-}" in
        clean)
            clean_build
            exit 0
            ;;
        rebuild)
            clean_build
            ;;
        help|--help|-h)
            echo "FaceAttend 自动编译脚本"
            echo ""
            echo "用法: $0 [选项]"
            echo ""
            echo "选项:"
            echo "  (无参数)      正常编译（自动检测 Qt 和 OpenCV）"
            echo "  clean         清理编译文件"
            echo "  rebuild       清理后重新编译"
            echo "  --qt-path     指定 Qt 安装路径"
            echo "  --opencv-path 指定 OpenCV 安装路径"
            echo "  help          显示帮助信息"
            echo ""
            echo "示例:"
            echo "  $0                              # 自动检测并编译"
            echo "  $0 --qt-path /opt/qt5           # 指定 Qt 路径"
            echo "  $0 --opencv-path /usr/local     # 指定 OpenCV 路径"
            echo "  $0 --qt-path ~/Qt5.14.2/5.14.2/gcc_64 --opencv-path /usr/local \\"
            echo "     # 同时指定 Qt 和 OpenCV 路径"
            echo "  $0 rebuild                      # 完全重新编译"
            exit 0
            ;;
        --qt-path)
            if [ -z "$2" ]; then
                echo -e "${RED}错误：--qt-path 需要指定路径${NC}"
                exit 1
            fi
            QT_BASE="$2"
            shift 2
            ;;
        --opencv-path)
            if [ -z "$2" ]; then
                echo -e "${RED}错误：--opencv-path 需要指定路径${NC}"
                exit 1
            fi
            OPENCV_BASE="$2"
            export OPENCV_DIR="$OPENCV_BASE"
            shift 2
            ;;
    esac
    
    # 查找并设置 Qt
    if ! find_qt; then
        exit 1
    fi
    
    setup_qt_env
    
    # 检查其他依赖
    check_opencv
    
    # 创建必要目录
    mkdir -p build
    
    # 编译流程
    cmake_configure
    build_project
    show_result
}

main "$@"
