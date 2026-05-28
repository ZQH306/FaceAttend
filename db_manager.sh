#!/bin/bash

# ============================================================
# FaceAttend - 数据库重置工具
# 用于清理考勤记录或完全重置数据库
# ============================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DB_FILE="$SCRIPT_DIR/build/attendance.db"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

echo -e "${CYAN}"
echo "╔══════════════════════════════════════╗"
echo "║   FaceAttend 数据库管理工具         ║"
echo "╚══════════════════════════════════════╝"
echo -e "${NC}"

# 检查数据库是否存在
if [ ! -f "$DB_FILE" ]; then
    echo -e "${YELLOW}[!] 数据库文件不存在: $DB_FILE${NC}"
    echo ""
    echo "可能的解决方案："
    echo "  1. 运行 ./run.sh 启动程序（会自动创建数据库）"
    echo "  2. 或者运行 ./build.sh rebuild 重新编译"
    exit 1
fi

echo -e "${GREEN}✓ 找到数据库: $DB_FILE${NC}"
echo ""

# 显示菜单
echo "请选择操作："
echo "  1) 查看今天的考勤记录"
echo "  2) 清除今天的所有考勤记录"
echo "  3) 清除所有考勤记录（保留员工信息）"
echo "  4) 完全重置数据库（删除所有数据）"
echo "  5) 查看所有员工列表"
echo "  0) 退出"
echo ""
read -p "输入选项 [0-5]: " choice

case $choice in
    1)
        echo -e "\n${YELLOW}[*] 今天的考勤记录：${NC}"
        sqlite3 "$DB_FILE" "SELECT id, employee_id, employee_name, check_in_time, status FROM attendance_records WHERE DATE(check_in_time) = DATE('now');"
        COUNT=$(sqlite3 "$DB_FILE" "SELECT COUNT(*) FROM attendance_records WHERE DATE(check_in_time) = DATE('now');")
        echo -e "\n总计: $COUNT 条记录"
        ;;
        
    2)
        echo -e "\n${YELLOW}[*] 正在清除今天的考勤记录...${NC}"
        sqlite3 "$DB_FILE" "DELETE FROM attendance_records WHERE DATE(check_in_time) = DATE('now');"
        if [ $? -eq 0 ]; then
            echo -e "${GREEN}✓ 已清除今天的所有考勤记录${NC}"
        else
            echo -e "${RED}✗ 清除失败${NC}"
        fi
        ;;
        
    3)
        echo -e "\n${YELLOW}[*] 正在清除所有考勤记录...${NC}"
        TOTAL=$(sqlite3 "$DB_FILE" "SELECT COUNT(*) FROM attendance_records;")
        sqlite3 "$DB_FILE" "DELETE FROM attendance_records;"
        if [ $? -eq 0 ]; then
            echo -e "${GREEN}✓ 已清除 $TOTAL 条考勤记录（员工信息保留）${NC}"
        else
            echo -e "${RED}✗ 清除失败${NC}"
        fi
        ;;
        
    4)
        echo -e "\n${RED}[!] 警告：这将删除所有数据（员工+考勤记录）！${NC}"
        read -p "确定要完全重置吗？(y/N) " confirm
        if [[ $confirm =~ ^[Yy]$ ]]; then
            rm -f "$DB_FILE"
            echo -e "${GREEN}✓ 数据库已完全重置${NC}"
            echo -e "${YELLOW}下次启动程序时会自动创建新的空数据库${NC}"
        else
            echo -e "${YELLOW}已取消操作${NC}"
        fi
        ;;
        
    5)
        echo -e "\n${YELLOW}[*] 员工列表：${NC}"
        sqlite3 "$DB_FILE" "SELECT id, name, department, face_image_path, register_time FROM employees;"
        COUNT=$(sqlite3 "$DB_FILE" "SELECT COUNT(*) FROM employees;")
        echo -e "\n总计: $COUNT 名员工"
        ;;
        
    0|*)
        echo -e "${YELLOW}退出${NC}"
        exit 0
        ;;
esac

echo ""
