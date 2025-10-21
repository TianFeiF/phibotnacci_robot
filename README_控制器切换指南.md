# 双臂机械臂控制器动态切换指南

## 🎯 问题解决方案

您提出的问题非常重要：当使用servo控制时，`left_arm_controller`和`right_arm_controller`会占用关节资源，导致`dual_arm_controller`无法启动，进而无法使用MoveIt的`plan_group`进行双臂协调控制。

我们的解决方案是**动态控制器切换**，允许您在不同的控制模式之间灵活切换。

## 🏗️ 系统架构

### 控制器组织
```
📦 控制器配置
├── 🎮 Servo控制模式
│   ├── left_arm_controller (激活)
│   ├── right_arm_controller (激活)
│   └── dual_arm_controller (停用)
│
└── 🤝 双臂MoveIt控制模式
    ├── left_arm_controller (停用)
    ├── right_arm_controller (停用)
    └── dual_arm_controller (激活)
```

### 动态切换机制
- **servo模式**: 用于实时控制和单臂MoveIt规划
- **双臂模式**: 用于plan_group的双臂协调控制
- **无缝切换**: 避免资源冲突，确保系统稳定

## 🚀 快速使用

### 1. 启动系统
```bash
cd /home/tian/phibotnacci_robot
source install/setup.bash
ros2 launch Dual_arm_servo Dual_arm_servo.launch.py
```

**注意**: 系统默认启动在servo控制模式

### 2. 切换控制器模式

#### 方法1: 使用Shell脚本（推荐）
```bash
# 切换到servo控制模式
cd /home/tian/phibotnacci_robot
./src/Dual_arm_servo/scripts/switch_mode.sh servo

# 切换到双臂MoveIt控制模式
./src/Dual_arm_servo/scripts/switch_mode.sh dual

# 检查当前状态
./src/Dual_arm_servo/scripts/switch_mode.sh status
```

#### 方法2: 使用Python脚本
```bash
# 切换到servo控制模式
python3 src/Dual_arm_servo/scripts/switch_controllers.py servo

# 切换到双臂MoveIt控制模式
python3 src/Dual_arm_servo/scripts/switch_controllers.py dual

# 检查当前状态
python3 src/Dual_arm_servo/scripts/switch_controllers.py status
```

#### 方法3: 快速切换简写
```bash
# 切换到servo模式 (简写)
./src/Dual_arm_servo/scripts/switch_mode.sh s

# 切换到双臂模式 (简写)
./src/Dual_arm_servo/scripts/switch_mode.sh d
```

## 🎮 使用场景

### 场景1: Servo实时控制
```bash
# 1. 确保处于servo模式
./src/Dual_arm_servo/scripts/switch_mode.sh servo

# 2. 使用键盘控制
# 键盘控制界面应该已经在运行，或者手动启动：
# ros2 run Dual_arm_servo dual_arm_keyboard_input
```

### 场景2: 单臂MoveIt规划
```bash
# 1. 确保处于servo模式
./src/Dual_arm_servo/scripts/switch_mode.sh servo

# 2. 在RViz中选择left_group或right_group
# 3. 进行运动规划和执行
```

### 场景3: 双臂协调控制
```bash
# 1. 切换到双臂模式
./src/Dual_arm_servo/scripts/switch_mode.sh dual

# 2. 在RViz中选择plan_group
# 3. 进行双臂协调运动规划
```

## 📋 状态检查

### 检查控制器状态
```bash
# 方法1: 使用我们的脚本
./src/Dual_arm_servo/scripts/switch_mode.sh status

# 方法2: 使用ROS2命令
ros2 control list_controllers
```

### 预期输出示例

**Servo控制模式：**
```
left_arm_controller     active  ✅
right_arm_controller    active  ✅
dual_arm_controller     inactive ❌
```

**双臂MoveIt控制模式：**
```
left_arm_controller     inactive ❌
right_arm_controller    inactive ❌
dual_arm_controller     active  ✅
```

## 🔧 故障排除

### 问题1: 切换失败
**可能原因**: 控制器管理器服务不可用
**解决方案**:
```bash
# 检查控制器管理器
ros2 node list | grep controller_manager

# 重启系统
pkill -f ros2
ros2 launch Dual_arm_servo Dual_arm_servo.launch.py
```

### 问题2: 双臂控制器无法启动
**可能原因**: 单臂控制器没有正确停用
**解决方案**:
```bash
# 强制停用单臂控制器
ros2 service call /controller_manager/switch_controller controller_manager_msgs/srv/SwitchController "
activate_controllers: [dual_arm_controller]
deactivate_controllers: [left_arm_controller, right_arm_controller]
strictness: 2
activate_asap: true"
```

### 问题3: servo节点无响应
**可能原因**: servo节点没有正确启动
**解决方案**:
```bash
# 检查servo节点
ros2 node list | grep servo

# 手动启动servo服务
ros2 service call /right_group/right_servo_node/start_servo std_srvs/srv/Trigger
ros2 service call /left_group/left_servo_node/start_servo std_srvs/srv/Trigger
```

## 🎯 最佳实践

### 1. 工作流程建议
```
开始 → Servo模式 → 实时控制/单臂规划 → 需要双臂协调 → 切换到双臂模式 → 双臂规划 → 返回Servo模式
```

### 2. 安全操作
- 在切换控制器之前，确保机械臂处于安全位置
- 观察切换过程中的日志输出，确认切换成功
- 在使用plan_group前，务必先切换到双臂模式

### 3. 效率提升
- 使用快速切换命令（`s`/`d`）节省时间
- 将常用命令添加到shell别名中
- 在脚本中集成切换命令，实现自动化

### 4. 创建别名（可选）
将以下内容添加到`~/.bashrc`：
```bash
# 双臂机械臂控制器切换别名
alias servo_mode='cd /home/tian/phibotnacci_robot && ./src/Dual_arm_servo/scripts/switch_mode.sh s'
alias dual_mode='cd /home/tian/phibotnacci_robot && ./src/Dual_arm_servo/scripts/switch_mode.sh d'
alias check_mode='cd /home/tian/phibotnacci_robot && ./src/Dual_arm_servo/scripts/switch_mode.sh status'
```

## 🎉 总结

这个动态控制器切换方案完美解决了您提出的问题：

✅ **解决资源冲突**: 避免控制器之间的关节资源竞争
✅ **灵活切换**: 根据需要在不同模式间切换
✅ **保持功能**: servo控制和双臂MoveIt控制都能正常使用
✅ **用户友好**: 提供多种切换方式和详细状态信息

现在您可以：
- 使用servo进行实时控制
- 使用单臂MoveIt进行精确规划
- 使用双臂MoveIt进行协调控制
- 在不同模式间无缝切换

🚀 您的双臂机械臂控制系统现在具备了完整的灵活性！ 