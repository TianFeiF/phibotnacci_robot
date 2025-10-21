#!/usr/bin/env python3

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import JointState
import threading

class DualJointStatesAggregator(Node):
    """
    聚合双臂机器人的关节状态节点
    订阅左右机械臂的joint_states话题，将它们合并后发布到/joint_states
    """
    
    def __init__(self):
        super().__init__('dual_joint_states_aggregator')
        
        # 初始化存储两个机械臂的关节状态
        self.left_joint_state = None
        self.right_joint_state = None
        self.motor_state = None
        
        # 线程锁，保证数据安全
        self.lock = threading.Lock()
        
        # 创建订阅者
        self.left_arm_sub = self.create_subscription(
            JointState,
            '/left_arm_controller/joint_states',
            self.left_arm_callback,
            10
        )
        
        self.right_arm_sub = self.create_subscription(
            JointState,
            '/right_arm_controller/joint_states',
            self.right_arm_callback,
            10
        )
        
        # 订阅电机状态
        self.motor_state_sub = self.create_subscription(
            JointState,
            '/motor_control/motor_state',
            self.motor_state_callback,
            10
        )
        
        # 创建发布者
        self.joint_states_pub = self.create_publisher(
            JointState,
            '/joint_states',
            10
        )
        
        # 创建定时器，定期发布合并的关节状态
        self.timer = self.create_timer(0.005, self.publish_combined_joint_states)  # 200Hz
        
        self.get_logger().info('双机械臂关节状态聚合器已启动')
        
    def left_arm_callback(self, msg):
        """左机械臂关节状态回调函数"""
        with self.lock:
            self.left_joint_state = msg
            
    def right_arm_callback(self, msg):
        """右机械臂关节状态回调函数"""
        with self.lock:
            self.right_joint_state = msg
            
    def motor_state_callback(self, msg):
        """电机状态回调函数"""
        with self.lock:
            self.motor_state = msg
            
    def publish_combined_joint_states(self):
        """发布合并的关节状态"""
        with self.lock:
            # 检查是否都有数据
            if self.left_joint_state is None or self.right_joint_state is None:
                return
                
            # 创建合并的关节状态消息
            combined_msg = JointState()
            
            # 使用最新的时间戳
            if self.left_joint_state.header.stamp.sec >= self.right_joint_state.header.stamp.sec:
                combined_msg.header.stamp = self.left_joint_state.header.stamp
            else:
                combined_msg.header.stamp = self.right_joint_state.header.stamp
                
            combined_msg.header.frame_id = ""
            
            # 获取base_link_follow_joint的数据 (motor_1)
            base_position = 0.0
            base_velocity = 0.0
            base_effort = 0.0
            
            if self.motor_state is not None and len(self.motor_state.name) > 0:
                # 查找motor_1在电机状态中的索引
                try:
                    motor_1_index = self.motor_state.name.index('motor_1')
                    if motor_1_index < len(self.motor_state.position):
                        base_position = self.motor_state.position[motor_1_index]
                    if motor_1_index < len(self.motor_state.velocity):
                        base_velocity = self.motor_state.velocity[motor_1_index]
                    if motor_1_index < len(self.motor_state.effort):
                        base_effort = self.motor_state.effort[motor_1_index]
                except ValueError:
                    # motor_1不在名称列表中，使用默认值0.0
                    pass
            
            # 合并关节名称、位置、速度和力矩，并添加base_link关节
            combined_msg.name = ['base_link_follow_joint'] + list(self.left_joint_state.name) + list(self.right_joint_state.name)
            combined_msg.position = [base_position] + list(self.left_joint_state.position) + list(self.right_joint_state.position)
            
            # 处理速度信息（如果存在），为base_link关节添加motor_1的速度值
            if len(self.left_joint_state.velocity) > 0 and len(self.right_joint_state.velocity) > 0:
                combined_msg.velocity = [base_velocity] + list(self.left_joint_state.velocity) + list(self.right_joint_state.velocity)
            elif len(self.left_joint_state.velocity) > 0:
                combined_msg.velocity = [base_velocity] + list(self.left_joint_state.velocity) + [0.0] * len(self.right_joint_state.position)
            elif len(self.right_joint_state.velocity) > 0:
                combined_msg.velocity = [base_velocity] + [0.0] * len(self.left_joint_state.position) + list(self.right_joint_state.velocity)
                
            # 处理力矩信息（如果存在），为base_link关节添加motor_1的力矩值
            if len(self.left_joint_state.effort) > 0 and len(self.right_joint_state.effort) > 0:
                combined_msg.effort = [base_effort] + list(self.left_joint_state.effort) + list(self.right_joint_state.effort)
            elif len(self.left_joint_state.effort) > 0:
                combined_msg.effort = [base_effort] + list(self.left_joint_state.effort) + [0.0] * len(self.right_joint_state.position)
            elif len(self.right_joint_state.effort) > 0:
                combined_msg.effort = [base_effort] + [0.0] * len(self.left_joint_state.position) + list(self.right_joint_state.effort)
            
            # 发布合并的关节状态
            self.joint_states_pub.publish(combined_msg)

def main(args=None):
    rclpy.init(args=args)
    
    node = DualJointStatesAggregator()
    
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()
