from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import ExecuteProcess

def generate_launch_description():
    return LaunchDescription([
        # Launch the monitor GUI
        ExecuteProcess(
            cmd=['ros2', 'run', 'monitor_system', 'monitor_gui'],
            output='screen',
            name='monitor_gui'
        )
    ])
