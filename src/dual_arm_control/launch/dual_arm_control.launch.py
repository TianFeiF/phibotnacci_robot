from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        # 双臂控制器节点
        Node(
            package='dual_arm_control',
            executable='dual_arm_control',
            name='dual_arm_control',
            output='screen',
            parameters=[
                {'left_arm_type': 63},    # 左臂类型：63
                {'right_arm_type': 63},   # 右臂类型：63
                {'left_follow': False},   # 左臂低跟随模式
                {'right_follow': False}   # 右臂低跟随模式
            ]
        ),
        
        # 关节状态聚合器节点
        Node(
            package='dual_joint_states_aggregator',
            executable='dual_joint_states_aggregator',
            name='dual_joint_states_aggregator',
            output='screen'
        )
    ])
