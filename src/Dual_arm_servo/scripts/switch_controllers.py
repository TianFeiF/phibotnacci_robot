#!/usr/bin/env python3
"""
双臂机械臂控制器切换脚本
允许在servo控制模式和双臂MoveIt控制模式之间切换
"""

import sys
import time
import rclpy
from rclpy.node import Node
from controller_manager_msgs.srv import SwitchController, ListControllers
from std_srvs.srv import Trigger

class ControllerSwitcher(Node):
    
    def __init__(self):
        super().__init__('controller_switcher')
        
        # 创建客户端
        self.switch_client = self.create_client(SwitchController, '/controller_manager/switch_controller')
        self.list_client = self.create_client(ListControllers, '/controller_manager/list_controllers')
        
        # 等待服务可用
        while not self.switch_client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info('等待控制器管理器服务...')
        
        # 定义控制器组
        self.servo_controllers = ['left_arm_controller', 'right_arm_controller']
        self.dual_arm_controllers = ['dual_arm_controller']
        self.essential_controllers = ['joint_state_broadcaster']
    
    def get_active_controllers(self):
        """获取当前激活的控制器"""
        request = ListControllers.Request()
        future = self.list_client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        
        if future.result() is not None:
            active_controllers = []
            for controller in future.result().controller:
                if controller.state == 'active':
                    active_controllers.append(controller.name)
            return active_controllers
        return []
    
    def switch_to_servo_mode(self):
        """切换到servo控制模式"""
        self.get_logger().info('🤖 切换到Servo控制模式...')
        
        # 停止双臂控制器，启动单臂控制器
        request = SwitchController.Request()
        request.activate_controllers = self.servo_controllers
        request.deactivate_controllers = self.dual_arm_controllers
        request.strictness = SwitchController.Request.STRICT
        request.activate_asap = True
        
        future = self.switch_client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        
        if future.result().ok:
            self.get_logger().info('✅ 成功切换到Servo控制模式')
            self.get_logger().info('   - 左臂控制器: 激活')
            self.get_logger().info('   - 右臂控制器: 激活')
            self.get_logger().info('   - 双臂控制器: 停用')
            self.get_logger().info('🎮 现在可以使用键盘控制或单臂MoveIt规划')
            return True
        else:
            self.get_logger().error('❌ 切换到Servo控制模式失败')
            return False
    
    def switch_to_dual_arm_mode(self):
        """切换到双臂MoveIt控制模式"""
        self.get_logger().info('🤝 切换到双臂MoveIt控制模式...')
        
        # 停用单臂控制器，启用双臂控制器
        request = SwitchController.Request()
        request.activate_controllers = self.dual_arm_controllers
        request.deactivate_controllers = self.servo_controllers
        request.strictness = SwitchController.Request.STRICT
        request.activate_asap = True
        
        future = self.switch_client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        
        if future.result().ok:
            self.get_logger().info('✅ 成功切换到双臂MoveIt控制模式')
            self.get_logger().info('   - 左臂控制器: 停用')
            self.get_logger().info('   - 右臂控制器: 停用')
            self.get_logger().info('   - 双臂控制器: 激活')
            self.get_logger().info('🎯 现在可以使用plan_group进行双臂协调规划')
            return True
        else:
            self.get_logger().error('❌ 切换到双臂MoveIt控制模式失败')
            return False
    
    def show_status(self):
        """显示当前控制器状态"""
        active_controllers = self.get_active_controllers()
        
        self.get_logger().info('📊 当前控制器状态:')
        
        # 检查servo控制器
        servo_active = all(ctrl in active_controllers for ctrl in self.servo_controllers)
        dual_active = all(ctrl in active_controllers for ctrl in self.dual_arm_controllers)
        
        for ctrl in self.servo_controllers:
            status = '✅ 激活' if ctrl in active_controllers else '❌ 停用'
            self.get_logger().info(f'   {ctrl}: {status}')
        
        for ctrl in self.dual_arm_controllers:
            status = '✅ 激活' if ctrl in active_controllers else '❌ 停用'
            self.get_logger().info(f'   {ctrl}: {status}')
        
        # 显示当前模式
        if servo_active and not dual_active:
            self.get_logger().info('🎮 当前模式: Servo控制模式')
        elif dual_active and not servo_active:
            self.get_logger().info('🤝 当前模式: 双臂MoveIt控制模式')
        else:
            self.get_logger().info('⚠️  当前模式: 未知状态')

def main():
    if len(sys.argv) < 2:
        print("使用方法:")
        print("  python3 switch_controllers.py servo    # 切换到servo控制模式")
        print("  python3 switch_controllers.py dual     # 切换到双臂MoveIt控制模式")
        print("  python3 switch_controllers.py status   # 显示当前状态")
        return
    
    rclpy.init()
    switcher = ControllerSwitcher()
    
    command = sys.argv[1].lower()
    
    if command == 'servo':
        success = switcher.switch_to_servo_mode()
    elif command == 'dual':
        success = switcher.switch_to_dual_arm_mode()
    elif command == 'status':
        switcher.show_status()
        success = True
    else:
        switcher.get_logger().error(f'未知命令: {command}')
        success = False
    
    switcher.destroy_node()
    rclpy.shutdown()
    
    if not success:
        sys.exit(1)

if __name__ == '__main__':
    main() 