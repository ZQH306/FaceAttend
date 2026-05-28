#!/bin/bash

# ============================================================
# FaceAttend - 数据目录清理和迁移脚本
# 用于删除根目录下的旧 faces/ 和 photos/ 文件夹
# 并确保所有数据都存储在 build/ 目录中
# ============================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

echo -e "${CYAN}"
echo "╔══════════════════════════════════════╗"
echo "║   FaceAttend 数据目录清理工具       ║"
echo "╚══════════════════════════════════════╝"
echo -e "${NC}"

# 检查根目录是否存在旧的 faces/ 或 photos/ 目录
FACES_EXISTS=false
PHOTOS_EXISTS=false

if [ -d "$SCRIPT_DIR/faces" ]; then
    FACES_EXISTS=true
fi

if [ -d "$SCRIPT_DIR/photos" ]; then
    PHOTOS_EXISTS=true
fi

if [ "$FACES_EXISTS" = false ] && [ "$PHOTOS_EXISTS" = false ]; then
    echo -e "${GREEN}✓ 根目录干净，没有需要清理的旧文件夹${NC}"
    echo ""
    echo "当前数据存储位置："
    echo "  人脸图片: $BUILD_DIR/faces/"
    echo "  拍照图片: $BUILD_DIR/photos/"
    echo "  数据库:   $BUILD_DIR/attendance.db"
    echo "  模型文件: $BUILD_DIR/face_model.yml"
    exit 0
fi

echo -e "${YELLOW}[!] 检测到根目录存在旧的数据文件夹：${NC}"
echo ""

if [ "$FACES_EXISTS" = true ]; then
    FACE_COUNT=$(find "$SCRIPT_DIR/faces" -name "*.jpg" 2>/dev/null | wc -l)
    echo -e "  ${RED}faces/${NC} (包含 $FACE_COUNT 张人脸图片)"
fi

if [ "$PHOTOS_EXISTS" = true ]; then
    PHOTO_COUNT=$(find "$SCRIPT_DIR/photos" -name "*.jpg" 2>/dev/null | wc -l)
    echo -e "  ${RED}photos/${NC} (包含 $PHOTO_COUNT 张拍照)"
fi

echo ""
echo -e "${YELLOW}这些文件可能是之前从根目录直接运行程序时产生的。${NC}"
echo -e "${YELLOW}现在程序应该从 build/ 目录运行，所有数据应存储在 build/ 下。${NC}"
echo ""

read -p "是否删除根目录的 faces/ 和 photos/ 文件夹？(y/N) " -n 1 -r
echo ""

if [[ ! $REPLY =~ ^[Yy]$ ]]; then
    echo -e "${YELLOW}已取消操作。${NC}"
    exit 0
fi

echo ""
echo -e "${YELLOW}[*] 正在清理...${NC}"

# 删除 faces 目录
if [ "$FACES_EXISTS" = true ]; then
    rm -rf "$SCRIPT_DIR/faces"
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}✓ 已删除 faces/${NC}"
    else
        echo -e "${RED}✗ 删除 faces/ 失败${NC}"
    fi
fi

# 删除 photos 目录
if [ "$PHOTOS_EXISTS" = true ]; then
    rm -rf "$SCRIPT_DIR/photos"
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}✓ 已删除 photos/${NC}"
    else
        echo -e "${RED}✗ 删除 photos/ 失败${NC}"
    fi
fi

# 确保build目录下的子目录存在
mkdir -p "$BUILD_DIR/faces" "$BUILD_DIR/photos"

echo ""
echo -e "${GREEN}╔══════════════════════════════════════╗${NC}"
echo -e "${GREEN}║         ✅ 清理完成！                 ║${NC}"
echo -e "${GREEN}╠══════════════════════════════════════╣${NC}"
echo -e "${GREEN}║                                     ║${NC}"
echo -e "${GREEN}║  数据存储位置（标准化后）：          ║${NC}"
echo -e "${GREEN}║  • 人脸图片: build/faces/            ║${NC}"
echo -e "${GREEN}║  • 拍照图片: build/photos/           ║${NC}"
echo -e "${GREEN}║  • 数据库:   build/attendance.db     ║${NC}"
echo -e "${GREEN}║  • 模型文件: build/face_model.yml    ║${NC}"
echo -e "${GREEN}║                                     ║${NC}"
echo -e "${GREEN}╚══════════════════════════════════════╝${NC}"
echo ""
echo -e "${CYAN}提示：如果之前注册过员工，需要重新注册。${NC}"
echo -e "${CYAN}因为旧的人脸图片已被清理。${NC}"
