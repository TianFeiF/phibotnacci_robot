#!/usr/bin/env python3

import rclpy
from rclpy.node import Node
from std_msgs.msg import String
import json
import random
import time

class MotorStatePublisher(Node):
    
    def __init__(self):
        super().__init__('motor_state_publisher')
        
        # Create publishers
        self.motor_state_publisher = self.create_publisher(
            String, 
            '/motor_control/motor_state', 
            10
        )
        
        self.operate_mode_publisher = self.create_publisher(
            String, 
            '/motor_control/operate_mode_state', 
            10
        )
        
        # Timers for publishing
        self.motor_state_timer = self.create_timer(1.0, self.publish_motor_state)  # Every 1 second
        self.mode_timer = self.create_timer(3.0, self.publish_operate_mode)  # Every 3 seconds
        
        self.get_logger().info('电机状态发布器已启动')
        self.get_logger().info('发布话题: /motor_control/motor_state')
        self.get_logger().info('发布话题: /motor_control/operate_mode_state')
        
        # Current mode
        self.modes = ['idle', 'initializing', 'running', 'error', 'emergency_stop']
        self.current_mode_index = 0
        
    def publish_motor_state(self):
        """发布电机状态信息"""
        
        # Generate random motor data
        motor_data = {
            'motor1_position': round(random.uniform(-180, 180), 2),
            'motor1_velocity': round(random.uniform(-10, 10), 2), 
            'motor1_current': round(random.uniform(0, 5), 2),
            'motor1_torque': round(random.uniform(0, 10), 2),
            'motor1_temperature': round(random.uniform(25, 65), 1),
            'motor2_position': round(random.uniform(-180, 180), 2),
            'motor2_velocity': round(random.uniform(-10, 10), 2),
            'motor2_current': round(random.uniform(0, 5), 2),
            'motor2_torque': round(random.uniform(0, 10), 2),
            'motor2_temperature': round(random.uniform(25, 65), 1),
            'system_voltage': round(random.uniform(22, 26), 1),
            'system_current': round(random.uniform(0, 15), 2),
            'encoder1_count': random.randint(0, 65535),
            'encoder2_count': random.randint(0, 65535),
        }
        
        # Convert to key:value format
        motor_state_str = ','.join([f"{key}:{value}" for key, value in motor_data.items()])
        
        msg = String()
        msg.data = motor_state_str
        
        self.motor_state_publisher.publish(msg)
        self.get_logger().debug(f'发布电机状态: {motor_state_str}')
        
    def publish_operate_mode(self):
        """发布运行模式状态"""
        
        mode_names = {
            'idle': '空闲模式',
            'initializing': '初始化中',
            'running': '正常运行',
            'error': '错误状态', 
            'emergency_stop': '紧急停止'
        }
        
        # Cycle through modes
        current_mode = self.modes[self.current_mode_index]
        mode_display = mode_names[current_mode]
        
        msg = String()
        msg.data = mode_display
        
        self.operate_mode_publisher.publish(msg)
        self.get_logger().info(f'发布运行模式: {mode_display}')
        
        # Move to next mode
        self.current_mode_index = (self.current_mode_index + 1) % len(self.modes)

def main(args=None):
    rclpy.init(args=args)
    
    publisher = MotorStatePublisher()
    
    try:
        rclpy.spin(publisher)
    except KeyboardInterrupt:
        publisher.get_logger().info('正在关闭电机状态发布器...')
    finally:
        publisher.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()
