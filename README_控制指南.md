# 双臂机械臂Servo控制系统使用指南

## 🚀 快速开始

### 1. 启动完整系统
```bash
cd /home/tian/phibotnacci_robot
source install/setup.bash
ros2 launch Dual_arm_servo Dual_arm_servo.launch.py
```

**重要：** 启动后会自动打开一个新的终端窗口用于键盘控制！

### 2. 键盘控制操作

系统启动5秒后会自动启动键盘控制界面。在键盘控制终端中：

#### 🎮 控制模式切换
- **`S`** - 循环切换控制模式：
  - 右臂模式 → 左臂模式 → 双臂同步 → 双臂镜像 → 右臂模式...
- **`T`** - 快速在右臂和左臂之间切换

#### 🎯 Cartesian空间控制（推荐）
- **方向键** - 在X/Y平面移动：
  - `↑` - 向前移动 (X+)
  - `↓` - 向后移动 (X-)
  - `←` - 向左移动 (Y-)
  - `→` - 向右移动 (Y+)
- **`;`** - 向上移动 (Z+)
- **`.`** - 向下移动 (Z-)
- **`7`** - 绕X轴旋转
- **`8`** - 绕Y轴旋转
- **`9`** - 绕Z轴旋转

#### 🔧 关节空间控制
- **`1`~`6`** - 直接控制对应关节
- **`R`** - 反转关节运动方向

#### 📐 坐标系控制
- **`W`** - 切换到世界坐标系 (base_link)
- **`E`** - 切换到末端执行器坐标系

#### 🛑 退出
- **`Q`** - 退出键盘控制

## 🎯 四种控制模式详解

### 1. 右臂模式
- 只控制右臂机械臂
- 适合单臂精确操作

### 2. 左臂模式
- 只控制左臂机械臂
- 适合单臂精确操作

### 3. 双臂同步模式
- 两个机械臂做相同的运动
- 适合搬运大物体、同步操作

### 4. 双臂镜像模式
- 两个机械臂做镜像运动
- 适合对称抓取、装配操作

## 🔍 系统状态检查

### 检查节点运行状态
```bash
ros2 node list | grep -E "(servo|keyboard)"
```
应该看到：
- `/dual_arm_keyboard_servo`
- `/left_group/left_servo_node`
- `/right_group/right_servo_node`

### 检查话题连接
```bash
ros2 topic info /right_group/right_servo_node/delta_twist_cmds
```
应该显示：Publisher count: 1, Subscription count: 1

### 检查控制器状态
```bash
ros2 control list_controllers
```
应该看到：
- `joint_state_broadcaster`: active
- `dual_arm_controller`: active

## 🎮 手动控制命令

如果键盘控制不工作，可以手动发送命令：

### 右臂Cartesian控制
```bash
# 向前移动
ros2 topic pub --once /right_group/right_servo_node/delta_twist_cmds geometry_msgs/msg/TwistStamped '{header: {frame_id: "base_link"}, twist: {linear: {x: 0.1}}}'

# 向上移动
ros2 topic pub --once /right_group/right_servo_node/delta_twist_cmds geometry_msgs/msg/TwistStamped '{header: {frame_id: "base_link"}, twist: {linear: {z: 0.1}}}'

# 旋转
ros2 topic pub --once /right_group/right_servo_node/delta_twist_cmds geometry_msgs/msg/TwistStamped '{header: {frame_id: "base_link"}, twist: {angular: {z: 0.1}}}'
```

### 左臂Cartesian控制
```bash
# 向前移动
ros2 topic pub --once /left_group/left_servo_node/delta_twist_cmds geometry_msgs/msg/TwistStamped '{header: {frame_id: "base_link"}, twist: {linear: {x: 0.1}}}'
```

### 关节空间控制
```bash
# 右臂第一个关节
ros2 topic pub --once /right_group/right_servo_node/delta_joint_cmds control_msgs/msg/JointJog '{header: {frame_id: "base_link"}, joint_names: ["right_joint_1"], velocities: [0.1]}'

# 左臂第一个关节
ros2 topic pub --once /left_group/left_servo_node/delta_joint_cmds control_msgs/msg/JointJog '{header: {frame_id: "base_link"}, joint_names: ["left_joint_1"], velocities: [0.1]}'
```

## 🔧 故障排除

### 问题1：键盘控制无反应
**解决方案：**
1. 确保焦点在键盘控制终端窗口上
2. 检查servo节点是否正常启动：
   ```bash
   ros2 node list | grep servo
   ```
3. 手动重启键盘控制：
   ```bash
   ros2 run Dual_arm_servo dual_arm_keyboard_input
   ```

### 问题2：机械臂不动
**解决方案：**
1. 检查控制器状态：
   ```bash
   ros2 control list_controllers
   ```
2. 检查servo服务状态：
   ```bash
   ros2 service call /right_group/right_servo_node/start_servo std_srvs/srv/Trigger
   ros2 service call /left_group/left_servo_node/start_servo std_srvs/srv/Trigger
   ```

### 问题3：RViz显示异常
**解决方案：**
1. 检查TF变换：
   ```bash
   ros2 run tf2_tools view_frames
   ```
2. 重启RViz：关闭RViz窗口，会自动重新启动

### 问题4：节点冲突
**解决方案：**
1. 完全停止系统：
   ```bash
   pkill -f ros2
   ```
2. 重新启动：
   ```bash
   ros2 launch Dual_arm_servo Dual_arm_servo.launch.py
   ```

## 🎊 使用技巧

### 精确控制
1. 使用 `E` 切换到末端执行器坐标系进行精细操作
2. 使用 `R` 反转运动方向进行微调
3. 在关节模式下控制单个关节

### 协调操作
1. 使用双臂同步模式进行对称操作
2. 使用双臂镜像模式进行相对操作
3. 先同步移动到大致位置，再切换单臂模式精调

### 安全操作
1. 先在仿真中测试，确认无碰撞
2. 使用小幅度运动，观察机械臂反应
3. 随时准备按 `Q` 退出控制

## 📊 系统架构

```
键盘输入 → Servo节点 → 轨迹合并器 → 统一控制器 → 机械臂
    ↓
  左/右臂
   Servo
    ↓
双臂轨迹合并
    ↓
  统一控制器
    ↓
  机械臂运动
```

现在您的双臂机械臂servo控制系统已经完全可用！🎉 