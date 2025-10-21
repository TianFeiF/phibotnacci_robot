#!/usr/bin/env python3

import launch
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='dual_joint_states_aggregator',
            executable='dual_joint_states_aggregator',
            name='dual_joint_states_aggregator',
            output='screen',
            parameters=[]
        )
    ])
