#!/bin/bash
# 切换到双臂协调控制模式

echo "正在切换到双臂协调控制模式..."

# 停用单臂控制器
ros2 control set_controller_state left_arm_controller inactive
ros2 control set_controller_state right_arm_controller inactive

# 激活双臂控制器
ros2 control set_controller_state dual_arm_controller active

echo "切换完成！现在可以使用 plan_group 进行双臂协调控制"
echo "当前控制器状态："
ros2 control list_controllers
