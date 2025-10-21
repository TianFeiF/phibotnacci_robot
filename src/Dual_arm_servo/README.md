# Robot Test Servo Package

这个包提供了robot_test双臂机器人的MoveIt Servo实时控制功能。该包已从原始的RML-63机器人移植并适配。

## 📁 包结构

```
robot_test_servo/
├── config/
│   ├── robot_test_servo_config.yaml          # 右臂servo配置
│   └── robot_test_left_arm_servo_config.yaml # 左臂servo配置
├── launch/
│   ├── robot_test_servo.launch.py            # 单臂控制启动文件
│   └── robot_test_dual_arm_servo.launch.py   # 双臂同时控制启动文件
├── src/
│   ├── servo_bridge_node.cpp                 # 单臂桥接节点源码
│   ├── dual_servo_bridge_node.cpp            # 双臂桥接节点源码
│   └── dual_arm_keyboard_input.cpp           # 🆕 双臂键盘控制程序
├── CMakeLists.txt
├── package.xml
└── README.md
```

## 🤖 支持的机器人

- **robot_test**: 双臂6自由度机器人
  - 右臂：`right_arm_plan_group` (Right_Arm_Joint_1 ~ Right_Arm_Joint_6)
  - 左臂：`left_arm_plan_group` (Left_Arm_Joint_1 ~ Left_Arm_Joint_6)

## 🚀 使用方法

### 1. 构建包

```bash
cd ~/ros2_project
colcon build --packages-select robot_test_servo
source install/setup.bash
```

### 2. 启动servo控制

#### 单臂控制

##### 控制右臂（默认）
```bash
ros2 launch robot_test_servo robot_test_servo.launch.py
```

##### 控制左臂
```bash
ros2 launch robot_test_servo robot_test_servo.launch.py arm:=left
```

#### 🆕 双臂同时控制
```bash
ros2 launch robot_test_servo robot_test_dual_arm_servo.launch.py
```

### 3. 🎮 键盘控制（推荐方式）

#### 🆕 启动双臂键盘控制
```bash
# 先启动servo系统
ros2 launch robot_test_servo robot_test_dual_arm_servo.launch.py

# 在新终端启动键盘控制
ros2 run robot_test_servo dual_arm_keyboard_input
```

#### 🎯 键盘控制操作指南

##### 控制模式切换
- **`S`** - 循环切换控制模式（右臂→左臂→双臂同步→双臂镜像→右臂...）
- **`T`** - 快速在右臂和左臂之间切换

##### Cartesian空间控制
- **方向键** - 在X/Y平面移动
  - `↑` - 向前 (X+)
  - `↓` - 向后 (X-)
  - `←` - 向左 (Y-)
  - `→` - 向右 (Y+)
- **`;`** - 向上 (Z+)
- **`.`** - 向下 (Z-)
- **`7`** - 绕X轴旋转
- **`8`** - 绕Y轴旋转
- **`9`** - 绕Z轴旋转

##### 关节空间控制
- **`1`~`6`** - 控制对应关节
- **`R`** - 反转运动方向

##### 坐标系控制
- **`W`** - 使用世界坐标系 (base_link)
- **`E`** - 使用末端执行器坐标系

##### 退出
- **`Q`** - 退出程序

#### 🎯 四种控制模式详解

1. **右臂模式** - 只控制右臂
2. **左臂模式** - 只控制左臂  
3. **双臂同步模式** - 两臂做相同运动
4. **双臂镜像模式** - 两臂做镜像运动（适合对称任务）

### 4. 手动发送servo命令

#### 单臂控制模式

##### Cartesian空间控制
```bash
# 发送twist命令到右臂
ros2 topic pub /servo_node/delta_twist_cmds geometry_msgs/msg/TwistStamped "{
  header: {frame_id: 'base_link'},
  twist: {linear: {x: 0.1, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.0}}
}"
```

##### 关节空间控制
```bash
# 发送关节增量命令
ros2 topic pub /servo_node/delta_joint_cmds control_msgs/msg/JointJog "{
  header: {frame_id: 'base_link'},
  joint_names: ['Right_Arm_Joint_1', 'Right_Arm_Joint_2', 'Right_Arm_Joint_3', 'Right_Arm_Joint_4', 'Right_Arm_Joint_5', 'Right_Arm_Joint_6'],
  displacements: [0.1, 0.0, 0.0, 0.0, 0.0, 0.0],
  velocities: [],
  duration: 1.0
}"
```

#### 🆕 双臂控制模式

##### 右臂Cartesian控制
```bash
ros2 topic pub /right_arm/delta_twist_cmds geometry_msgs/msg/TwistStamped "{
  header: {frame_id: 'base_link'},
  twist: {linear: {x: 0.1, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.0}}
}"
```

##### 左臂Cartesian控制
```bash
ros2 topic pub /left_arm/delta_twist_cmds geometry_msgs/msg/TwistStamped "{
  header: {frame_id: 'base_link'},
  twist: {linear: {x: -0.1, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.0}}
}"
```

##### 右臂关节控制
```bash
ros2 topic pub /right_arm/delta_joint_cmds control_msgs/msg/JointJog "{
  header: {frame_id: 'base_link'},
  joint_names: ['Right_Arm_Joint_1', 'Right_Arm_Joint_2', 'Right_Arm_Joint_3', 'Right_Arm_Joint_4', 'Right_Arm_Joint_5', 'Right_Arm_Joint_6'],
  displacements: [0.1, 0.0, 0.0, 0.0, 0.0, 0.0]
}"
```

##### 左臂关节控制
```bash
ros2 topic pub /left_arm/delta_joint_cmds control_msgs/msg/JointJog "{
  header: {frame_id: 'base_link'},
  joint_names: ['Left_Arm_Joint_1', 'Left_Arm_Joint_2', 'Left_Arm_Joint_3', 'Left_Arm_Joint_4', 'Left_Arm_Joint_5', 'Left_Arm_Joint_6'],
  displacements: [0.1, 0.0, 0.0, 0.0, 0.0, 0.0]
}"
```

## 🔧 配置文件说明

### robot_test_servo_config.yaml
- **move_group_name**: `right_arm_plan_group`
- **ee_frame_name**: `Right_Arm_Link_6`
- **command_out_topic**: `~/joint_trajectory` (相对于命名空间)
- **is_primary_planning_scene_monitor**: `true`

### robot_test_left_arm_servo_config.yaml
- **move_group_name**: `left_arm_plan_group`
- **ee_frame_name**: `Left_Arm_Link_6`
- **command_out_topic**: `~/joint_trajectory` (相对于命名空间)
- **is_primary_planning_scene_monitor**: `false`

## 🔗 节点和话题

### 单臂模式节点
- `servo_node`: MoveIt Servo主节点
- `servo_bridge_node`: 桥接节点，将轨迹转换为实际机器人命令

### 🆕 双臂模式节点
- `right_servo_node`: 右臂MoveIt Servo节点 (命名空间: `/right_arm`)
- `left_servo_node`: 左臂MoveIt Servo节点 (命名空间: `/left_arm`)
- `dual_servo_bridge_node`: 双臂桥接节点，同时处理两臂的轨迹命令
- 🎮 `dual_arm_keyboard_input`: 双臂键盘控制节点

### 重要话题

#### 单臂模式
- **输入**:
  - `/servo_node/delta_twist_cmds` (geometry_msgs/TwistStamped)
  - `/servo_node/delta_joint_cmds` (control_msgs/JointJog)
  
- **输出**:
  - `/right_arm_plan_group_controller/joint_trajectory` 或 `/left_arm_plan_group_controller/joint_trajectory`
  - `/rm_driver/movej_canfd_cmd` (rm_ros_interfaces/Jointpos)

#### 🆕 双臂模式
- **输入**:
  - `/right_arm/delta_twist_cmds` (geometry_msgs/TwistStamped)
  - `/left_arm/delta_twist_cmds` (geometry_msgs/TwistStamped)
  - `/right_arm/delta_joint_cmds` (control_msgs/JointJog)
  - `/left_arm/delta_joint_cmds` (control_msgs/JointJog)
  
- **输出**:
  - `/right_arm/joint_trajectory` (trajectory_msgs/JointTrajectory)
  - `/left_arm/joint_trajectory` (trajectory_msgs/JointTrajectory)
  - `/rm_driver/right_arm/movej_canfd_cmd` (rm_ros_interfaces/Jointpos)
  - `/rm_driver/left_arm/movej_canfd_cmd` (rm_ros_interfaces/Jointpos)

## ⚙️ 参数配置

### servo_bridge_node参数 (单臂模式)
- `target_arm`: "right" 或 "left" (默认: "right")

### 🆕 dual_servo_bridge_node参数 (双臂模式)
- `enable_coordination`: 启用双臂协调检查 (默认: false)
- `safety_check`: 启用安全检查 (默认: true)

示例：
```bash
# 单臂模式
ros2 run robot_test_servo servo_bridge_node --ros-args -p target_arm:=left

# 双臂模式
ros2 run robot_test_servo dual_servo_bridge_node --ros-args -p enable_coordination:=true -p safety_check:=true

# 🎮 键盘控制（无需额外参数）
ros2 run robot_test_servo dual_arm_keyboard_input
```

## 📝 从RML-63移植的改进

1. ✅ **包名统一**: `rml_63_servo` → `robot_test_servo`
2. ✅ **依赖更新**: `rml_63_description`, `rml_63_moveit` → `robot_test`, `robot_test_moveit`
3. ✅ **双臂支持**: 添加左臂和右臂的独立配置
4. ✅ **话题适配**: 更新控制器话题名称
5. ✅ **参数化**: 支持运行时选择控制目标臂
6. ✅ **文件组织**: 清理旧文件，统一命名规范
7. 🆕 **双臂同时控制**: 支持左右臂同时独立控制
8. 🆕 **安全检查**: 添加关节限制和协调检查
9. 🆕 **命名空间**: 使用ROS2命名空间分离双臂控制
10. 🎮 **键盘控制**: 直观的键盘控制界面，支持四种控制模式

## ⚠️ 注意事项

1. **关节映射**: 左臂的关节角度映射可能需要根据实际机械臂运动学调整
2. **安全限制**: 建议在实际机器人上测试前先在仿真环境中验证
3. **控制器**: 确保相应的arm controllers已正确启动
4. **坐标系**: 所有命令应该在`base_link`坐标系下发送
5. **双臂协调**: 在双臂模式下，注意避免双臂碰撞和工作空间冲突
6. **命名空间**: 双臂模式下确保使用正确的命名空间发送命令
7. 🎮 **键盘控制**: 确保终端焦点在键盘控制程序上

## 🛠️ 故障排除

### 常见问题

1. **找不到planning group**: 检查MoveIt配置是否正确加载
2. **servo无响应**: 确认控制器已启动并且话题名称正确
3. **关节角度异常**: 检查servo_bridge_node中的关节映射
4. **双臂不同步**: 检查两个servo节点是否都正常运行
5. **命名空间错误**: 确认发送命令到正确的命名空间话题
6. 🎮 **键盘无反应**: 确保终端窗口获得焦点，检查servo系统是否正常运行

### 调试命令

```bash
# 检查活跃话题
ros2 topic list | grep -E "(servo|trajectory|joint)"

# 监控servo状态 (单臂模式)
ros2 topic echo /servo_node/status

# 监控双臂servo状态
ros2 topic echo /right_arm/status
ros2 topic echo /left_arm/status

# 检查控制器状态
ros2 control list_controllers

# 检查节点状态
ros2 node list | grep servo

# 🎮 测试键盘输入话题
ros2 topic echo /right_arm/delta_twist_cmds
ros2 topic echo /left_arm/delta_twist_cmds
```

## 🎯 双臂控制技巧

### 使用键盘控制进行协调任务

#### 🤝 同步抓取
1. 按 `S` 切换到"双臂同步模式"
2. 使用方向键同时移动两臂接近目标
3. 使用 `;` 键同时下降
4. 切换到关节模式微调抓取姿态

#### 🪞 镜像操作  
1. 按 `S` 切换到"双臂镜像模式"
2. 使用方向键进行对称操作
3. 适合对称抓取、搬运等任务

#### 🎯 精确定位
1. 使用 `T` 键在左右臂间快速切换
2. 分别调整每个臂的位置
3. 使用 `E` 键切换到末端执行器坐标系进行精细调整

### 手动命令进行高级控制

#### 同步运动
```bash
# 同时让两臂向前运动
ros2 topic pub /right_arm/delta_twist_cmds geometry_msgs/msg/TwistStamped "{header: {frame_id: 'base_link'}, twist: {linear: {x: 0.1}}}" &
ros2 topic pub /left_arm/delta_twist_cmds geometry_msgs/msg/TwistStamped "{header: {frame_id: 'base_link'}, twist: {linear: {x: 0.1}}}"
```

#### 镜像运动
```bash
# 右臂向右，左臂向左
ros2 topic pub /right_arm/delta_twist_cmds geometry_msgs/msg/TwistStamped "{header: {frame_id: 'base_link'}, twist: {linear: {y: 0.1}}}" &
ros2 topic pub /left_arm/delta_twist_cmds geometry_msgs/msg/TwistStamped "{header: {frame_id: 'base_link'}, twist: {linear: {y: -0.1}}}"
```

## 🚀 快速开始示例

```bash
# 1. 构建和源码
cd ~/ros2_project
colcon build --packages-select robot_test_servo
source install/setup.bash

# 2. 启动双臂servo系统
ros2 launch robot_test_servo robot_test_dual_arm_servo.launch.py

# 3. 在新终端启动键盘控制
ros2 run robot_test_servo dual_arm_keyboard_input

# 4. 尝试操作：
#    - 按 'S' 切换到双臂同步模式
#    - 使用方向键移动双臂
#    - 按 'T' 切换到单臂模式
#    - 按 'Q' 退出
```

## 🎊 总结

现在您拥有了一个功能完整的双臂机器人servo控制系统，包括：

- 🤖 **完整的双臂支持** - 独立或协调控制
- 🎮 **直观的键盘接口** - 四种控制模式
- 🛡️ **安全保护机制** - 关节限制和协调检查  
- 📊 **丰富的监控工具** - 状态反馈和调试信息
- 🔧 **高度可配置** - 适应不同应用需求

享受您的双臂机器人控制体验！🚀