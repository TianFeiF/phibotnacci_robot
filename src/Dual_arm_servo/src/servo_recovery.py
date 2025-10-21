#!/usr/bin/env python3
"""
Servo Recovery Script - 用于重置卡住的MoveIt Servo状态
"""

import rclpy
from rclpy.node import Node
from std_srvs.srv import Trigger, Empty
import time
import sys

class ServoRecovery(Node):
    def __init__(self):
        super().__init__('servo_recovery')
        
        # 服务客户端
        self.right_stop_client = self.create_client(Trigger, '/right_arm/right_servo_node/stop_servo')
        self.right_reset_client = self.create_client(Empty, '/right_arm/right_servo_node/reset_servo_status')
        self.right_start_client = self.create_client(Trigger, '/right_arm/right_servo_node/start_servo')
        
        self.left_stop_client = self.create_client(Trigger, '/left_arm/left_servo_node/stop_servo')
        self.left_reset_client = self.create_client(Empty, '/left_arm/left_servo_node/reset_servo_status')
        self.left_start_client = self.create_client(Trigger, '/left_arm/left_servo_node/start_servo')
        
    def reset_servo(self, arm='both'):
        """重置servo状态"""
        self.get_logger().info(f"开始重置 {arm} 臂的servo状态...")
        
        if arm in ['both', 'right']:
            self._reset_arm_servo('right', 
                                self.right_stop_client, 
                                self.right_reset_client, 
                                self.right_start_client)
        
        if arm in ['both', 'left']:
            self._reset_arm_servo('left', 
                                self.left_stop_client, 
                                self.left_reset_client, 
                                self.left_start_client)
        
        self.get_logger().info("Servo重置完成！")
    
    def _reset_arm_servo(self, arm_name, stop_client, reset_client, start_client):
        """重置单个机械臂的servo"""
        try:
            # 1. 停止servo
            self.get_logger().info(f"停止{arm_name}臂servo...")
            if stop_client.wait_for_service(timeout_sec=2.0):
                stop_req = Trigger.Request()
                stop_future = stop_client.call_async(stop_req)
                rclpy.spin_until_future_complete(self, stop_future, timeout_sec=5.0)
                
                if stop_future.result() and stop_future.result().success:
                    self.get_logger().info(f"{arm_name}臂servo已停止")
                else:
                    self.get_logger().warn(f"停止{arm_name}臂servo失败")
            
            time.sleep(0.5)
            
            # 2. 重置状态
            self.get_logger().info(f"重置{arm_name}臂servo状态...")
            if reset_client.wait_for_service(timeout_sec=2.0):
                reset_req = Empty.Request()
                reset_future = reset_client.call_async(reset_req)
                rclpy.spin_until_future_complete(self, reset_future, timeout_sec=5.0)
                self.get_logger().info(f"{arm_name}臂servo状态已重置")
            
            time.sleep(0.5)
            
            # 3. 重新启动servo
            self.get_logger().info(f"重新启动{arm_name}臂servo...")
            if start_client.wait_for_service(timeout_sec=2.0):
                start_req = Trigger.Request()
                start_future = start_client.call_async(start_req)
                rclpy.spin_until_future_complete(self, start_future, timeout_sec=5.0)
                
                if start_future.result() and start_future.result().success:
                    self.get_logger().info(f"{arm_name}臂servo已重新启动！")
                else:
                    self.get_logger().warn(f"启动{arm_name}臂servo失败")
            
        except Exception as e:
            self.get_logger().error(f"重置{arm_name}臂servo时出错: {str(e)}")

def main():
    rclpy.init()
    
    # 解析命令行参数
    arm = 'both'  # 默认重置双臂
    if len(sys.argv) > 1:
        if sys.argv[1] in ['left', 'right', 'both']:
            arm = sys.argv[1]
        else:
            print("用法: ros2 run robot_test_servo servo_recovery [left|right|both]")
            print("示例: ros2 run robot_test_servo servo_recovery right")
            return
    
    recovery = ServoRecovery()
    recovery.reset_servo(arm)
    
    rclpy.shutdown()
    print(f"\n✅ {arm}臂servo已重置完成，可以继续控制了！")

if __name__ == '__main__':
    main() 