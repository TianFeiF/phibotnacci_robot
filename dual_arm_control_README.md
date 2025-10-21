# 双臂控制系统实现说明

## 系统架构

本系统实现了睿尔曼双机械臂的完整控制架构，包含两个主要组件：

### 1. dual_arm_control - 双臂控制桥梁
**功能**: MoveIt2与真实双机械臂之间的通信桥梁
**位置**: `/src/dual_arm_control/`

#### 系统组成:
```
dual_arm_control (主节点)
├── SingleArmController (左臂控制器)
│   ├── Action Server: /left_arm_controller/follow_joint_trajectory
│   ├── Publisher: /left_arm_controller/rm_driver/movej_canfd_cmd
│   └── Subscriber: /left_arm_controller/rm_driver/move_stop_cmd
└── SingleArmController (右臂控制器)
    ├── Action Server: /right_arm_controller/follow_joint_trajectory  
    ├── Publisher: /right_arm_controller/rm_driver/movej_canfd_cmd
    └── Subscriber: /right_arm_controller/rm_driver/move_stop_cmd
```

#### 核心功能:
- **轨迹接收**: 通过FollowJointTrajectory Action接收MoveIt2规划的轨迹
- **三次样条插值**: 将粗略轨迹点细分为20ms间隔的密集轨迹
- **透传发布**: 将细分轨迹发布到rm_driver的movej_canfd_cmd话题
- **并行处理**: 左右臂独立处理，互不干扰

### 2. dual_joint_states_aggregator - 关节状态聚合器  
**功能**: 聚合双机械臂关节状态并发布统一的joint_states
**位置**: `/src/dual_joint_states_aggregator/`

#### 系统组成:
```
dual_joint_states_aggregator
├── Subscribers:
│   ├── /left_arm_controller/joint_states
│   └── /right_arm_controller/joint_states  
└── Publisher:
    └── /joint_states (添加base_link_active_joint, base_link_follow_joint)
```

#### 核心功能:
- **关节状态订阅**: 订阅左右机械臂的独立关节状态
- **数据聚合**: 合并两臂关节数据到统一消息
- **base_link关节**: 自动添加base_link_active_joint和base_link_follow_joint (值为0.0)
- **高频发布**: 200Hz频率发布合并后的关节状态

## 话题与Action映射

### 当前系统话题结构:
```
MoveIt2规划输出:
├── /left_arm_controller/follow_joint_trajectory (Action)
├── /right_arm_controller/follow_joint_trajectory (Action)  
└── /dual_arm_controller/follow_joint_trajectory (Action) [现有系统]

双臂控制输出:
├── /left_arm_controller/rm_driver/movej_canfd_cmd
├── /right_arm_controller/rm_driver/movej_canfd_cmd
└── /joint_states (聚合后的关节状态)
```

## 启动方式

### 完整双臂系统启动:
```bash
# 1. 启动双机械臂驱动
ros2 launch rm_driver dual_rm_63_driver.launch.py

# 2. 启动双臂控制系统
ros2 launch dual_arm_control dual_arm_control.launch.py

# 3. 启动MoveIt2规划系统
ros2 launch Dual_arm_moveit demo.launch.py
```

### 单独启动控制器:
```bash
# 只启动双臂控制器
ros2 launch dual_arm_control dual_arm_control.launch.py

# 或者单独启动关节状态聚合器
ros2 run dual_joint_states_aggregator dual_joint_states_aggregator
```

## 参数配置

### dual_arm_control参数:
- `left_arm_type`: 左臂型号 (默认: 63)
- `right_arm_type`: 右臂型号 (默认: 63)  
- `left_follow`: 左臂跟随模式 (默认: false - 低跟随)
- `right_follow`: 右臂跟随模式 (默认: false - 低跟随)

### 跟随模式说明:
- **高跟随 (true)**: 机械臂运动与透传完全一致，控制精细但要求高
- **低跟随 (false)**: 基本跟随透传，可能丢弃来不及的点，但使用简单

## 验证方法

### 1. 检查Action服务器:
```bash
ros2 action list
# 应显示:
# /left_arm_controller/follow_joint_trajectory
# /right_arm_controller/follow_joint_trajectory
```

### 2. 检查话题发布:
```bash
ros2 topic list | grep movej_canfd_cmd
# 应显示:
# /left_arm_controller/rm_driver/movej_canfd_cmd
# /right_arm_controller/rm_driver/movej_canfd_cmd

ros2 topic hz /joint_states
# 应显示约200Hz的发布频率
```

### 3. 测试轨迹发送:
```bash
# 通过MoveIt2 RViz界面规划并执行双臂运动
# 观察终端日志确认轨迹接收和插值处理
```

## 技术特点

1. **模块化设计**: 左右臂控制器完全独立，易于维护和扩展
2. **线程安全**: 使用mutex保护共享数据，支持并发操作
3. **高效插值**: 三次样条插值算法确保轨迹平滑性
4. **状态反馈**: 实时发布轨迹执行状态和关节状态
5. **错误处理**: 完善的异常处理和日志记录
6. **参数化配置**: 支持不同机械臂型号和控制模式

## 与原系统对比

| 特性 | 原rm_control | dual_arm_control |
|------|-------------|------------------|
| 支持机械臂数量 | 单臂 | 双臂 |
| Action接口 | /rm_group_controller/follow_joint_trajectory | 分别支持左右臂Action |
| 并行处理 | 不支持 | 支持左右臂同时执行不同轨迹 |
| 关节状态聚合 | 不需要 | 自动聚合并添加base_link关节 |
| 扩展性 | 有限 | 易于扩展到多臂系统 |

这个实现为睿尔曼双机械臂系统提供了完整的MoveIt2控制解决方案，保持了与原有rm_control相同的核心功能，同时扩展了对双臂并行控制的支持。
