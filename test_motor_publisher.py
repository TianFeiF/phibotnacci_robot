#!/usr/bin/env python3

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import JointState
from eu_motor_control.msg import OperateMode
import random
import math
import time

class MotorDataPublisher(Node):
    
    def __init__(self):
        super().__init__('motor_data_publisher')
        
        # Create publishers
        self.joint_state_publisher = self.create_publisher(
            JointState, 
            '/motor_control/motor_state', 
            10
        )
        
        self.operate_mode_publisher = self.create_publisher(
            OperateMode, 
            '/motor_control/operate_mode_state', 
            10
        )
        
        # Timers for publishing
        self.joint_timer = self.create_timer(0.1, self.publish_joint_state)  # 10Hz
        self.mode_timer = self.create_timer(2.0, self.publish_operate_modes)  # 0.5Hz
        
        self.get_logger().info('电机数据发布器已启动')
        self.get_logger().info('发布话题: /motor_control/motor_state (sensor_msgs/JointState)')
        self.get_logger().info('发布话题: /motor_control/operate_mode_state (eu_motor_control/OperateMode)')
        
        # Joint names
        self.joint_names = ['joint1', 'joint2', 'joint3', 'joint4', 'joint5', 'joint6']
        
        # Motor names for operate mode
        self.motor_names = ['left_arm_motor', 'right_arm_motor', 'base_motor', 'gripper_motor']
        
        # Current positions (simulate movement)
        self.current_positions = [0.0] * len(self.joint_names)
        self.target_positions = [random.uniform(-3.14, 3.14) for _ in self.joint_names]
        
        # Motor modes cycle
        self.mode_cycle_index = 0
        
    def publish_joint_state(self):
        """发布关节状态信息"""
        
        msg = JointState()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = 'base_link'
        
        msg.name = self.joint_names
        
        # Simulate smooth movement towards target
        for i in range(len(self.joint_names)):
            # Move towards target position
            diff = self.target_positions[i] - self.current_positions[i]
            if abs(diff) > 0.01:
                self.current_positions[i] += diff * 0.02  # Smooth movement
            else:
                # Reached target, set new target
                self.target_positions[i] = random.uniform(-3.14, 3.14)
        
        msg.position = self.current_positions
        
        # Generate velocities (derivative of position changes)
        msg.velocity = [random.uniform(-0.5, 0.5) for _ in self.joint_names]
        
        # Generate torques/efforts
        msg.effort = [random.uniform(-10.0, 10.0) for _ in self.joint_names]
        
        self.joint_state_publisher.publish(msg)
        
    def publish_operate_modes(self):
        """发布所有电机的运行模式"""
        
        # Cycle through different modes for demonstration
        modes = [0, 1, 2, 3, 6, 8, -1, -2]  # Different operation modes
        
        for i, motor_name in enumerate(self.motor_names):
            msg = OperateMode()
            msg.name = motor_name
            
            # Each motor has different mode based on index and time
            mode_index = (self.mode_cycle_index + i) % len(modes)
            msg.operate_mode = modes[mode_index]
            
            # Some motors are enabled, some are not
            msg.enable_state = (i % 3) != 0  # Most motors enabled except every 3rd
            
            self.operate_mode_publisher.publish(msg)
            
            # Small delay between motor messages
            time.sleep(0.1)
        
        self.get_logger().info(f'发布了 {len(self.motor_names)} 个电机的运行模式')
        
        # Move to next cycle
        self.mode_cycle_index = (self.mode_cycle_index + 1) % len(modes)

def main(args=None):
    rclpy.init(args=args)
    
    publisher = MotorDataPublisher()
    
    try:
        rclpy.spin(publisher)
    except KeyboardInterrupt:
        publisher.get_logger().info('正在关闭电机数据发布器...')
    finally:
        publisher.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()
