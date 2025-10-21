#!/bin/bash

# 双臂机械臂控制器模式切换脚本
# 简化版本，方便快速切换

# 获取脚本所在目录
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}🤖 双臂机械臂控制器模式切换工具${NC}"
echo "================================="

if [ $# -eq 0 ]; then
    echo -e "${YELLOW}使用方法:${NC}"
    echo "  $0 servo    # 切换到Servo控制模式"
    echo "  $0 dual     # 切换到双臂MoveIt控制模式"
    echo "  $0 status   # 显示当前状态"
    echo ""
    echo -e "${YELLOW}快速切换:${NC}"
    echo "  $0 s        # 切换到Servo模式 (简写)"
    echo "  $0 d        # 切换到双臂模式 (简写)"
    exit 1
fi

# 命令映射
case "$1" in
    "servo"|"s")
        MODE="servo"
        echo -e "${GREEN}切换到Servo控制模式...${NC}"
        ;;
    "dual"|"d")
        MODE="dual"
        echo -e "${GREEN}切换到双臂MoveIt控制模式...${NC}"
        ;;
    "status"|"st")
        MODE="status"
        echo -e "${GREEN}显示当前状态...${NC}"
        ;;
    *)
        echo -e "${RED}错误: 未知命令 '$1'${NC}"
        exit 1
        ;;
esac

# 执行Python脚本
python3 "$SCRIPT_DIR/switch_controllers.py" "$MODE"

if [ $? -eq 0 ]; then
    echo -e "${GREEN}✅ 操作完成!${NC}"
else
    echo -e "${RED}❌ 操作失败!${NC}"
    exit 1
fi 