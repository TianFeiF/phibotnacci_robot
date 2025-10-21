#!/bin/bash

# 网络监控系统启动脚本
# 用于监听 192.168.10.122:8080

echo "==================================="
echo "    网络监控系统"
echo "    目标: 192.168.10.122:8080"
echo "==================================="

# 切换到工作目录
cd /home/phi/phibotnacci_robot

# 加载ROS2环境
source install/setup.bash

# 启动监控程序
echo "启动监控界面..."
ros2 run monitor_system monitor_gui
