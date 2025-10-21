import os
import yaml
from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
from launch_ros.actions import ComposableNodeContainer
from launch_ros.descriptions import ComposableNode
from launch.actions import ExecuteProcess, DeclareLaunchArgument, TimerAction
from launch.substitutions import LaunchConfiguration
import xacro
from moveit_configs_utils import MoveItConfigsBuilder
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.actions import IncludeLaunchDescription

def load_file(package_name, file_path):
    package_path = get_package_share_directory(package_name)
    absolute_file_path = os.path.join(package_path, file_path)

    try:
        with open(absolute_file_path, "r") as file:
            return file.read()
    except EnvironmentError:  # parent of IOError, OSError *and* WindowsError where available
        return None


def load_yaml(package_name, file_path):
    package_path = get_package_share_directory(package_name)
    absolute_file_path = os.path.join(package_path, file_path)

    try:
        with open(absolute_file_path, "r") as file:
            return yaml.safe_load(file)
    except EnvironmentError:  # parent of IOError, OSError *and* WindowsError where available
        return None


def generate_launch_description():
    
    # MoveIt configuration for Dual_arm_robot
    moveit_config = (
        MoveItConfigsBuilder("Dual_arm_robot", package_name="Dual_arm_moveit")
        .robot_description(file_path="config/Dual_arm_robot.urdf.xacro")
        .robot_description_semantic(file_path="config/Dual_arm_robot.srdf")
        .robot_description_kinematics(file_path="config/kinematics.yaml")
        .joint_limits(file_path="config/joint_limits.yaml")
        .trajectory_execution(file_path="config/moveit_controllers.yaml")
        .planning_pipelines(
            pipelines=["ompl"]
        )
        .to_moveit_configs()
    )

    # Get parameters for both servo nodes
    right_servo_yaml = load_yaml("Dual_arm_servo", "config/right_arm_config.yaml")
    left_servo_yaml = load_yaml("Dual_arm_servo", "config/left_arm_config.yaml")
    
    right_servo_params = {"moveit_servo": right_servo_yaml}
    left_servo_params = {"moveit_servo": left_servo_yaml}

    # RViz
    rviz_config_file = (
        get_package_share_directory("Dual_arm_moveit") + "/config/moveit.rviz"
    )
    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="log",
        arguments=["-d", rviz_config_file],
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
        ],
    )

    # ros2_control using FakeSystem as hardware
    ros2_controllers_path = os.path.join(
        get_package_share_directory("Dual_arm_moveit"),
        "config",
        "ros2_controllers.yaml",
    )
    ros2_control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[moveit_config.robot_description, ros2_controllers_path],
        output="screen",
    )

    joint_state_broadcaster_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "joint_state_broadcaster",
            "--controller-manager-timeout",
            "300",
            "--controller-manager",
            "/controller_manager",
        ],
    )

    # Spawn individual arm controllers (for servo control)
    left_arm_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["left_arm_controller", "-c", "/controller_manager"],
    )

    right_arm_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["right_arm_controller", "-c", "/controller_manager"],
    )

    # Note: dual_arm_controller is not auto-started to avoid resource conflicts
    # Use the switch_controllers.py script to enable dual arm control when needed
    
    # Load dual_arm_controller but keep it inactive
    dual_arm_controller_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["dual_arm_controller", "-c", "/controller_manager", "--inactive"],
    )

    # MoveGroup Node - 添加运动规划支持
    move_group_node = Node(
        package="moveit_ros_move_group",
        executable="move_group",
        name="move_group",
        output="screen",
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
            moveit_config.joint_limits,
            moveit_config.trajectory_execution,
            moveit_config.planning_pipelines,
            {"is_primary_planning_scene_monitor": True},
        ],
    )
    
    # 双臂键盘控制节点 - 这是控制的关键！
    dual_arm_keyboard_input = Node(
        package="Dual_arm_servo",
        executable="dual_arm_keyboard_input",
        name="dual_arm_keyboard_servo",
        output="screen",
        prefix="gnome-terminal --",  # 在新终端中启动键盘控制
    )
    

    # Launch as much as possible in components
    container = ComposableNodeContainer(
        name="Dual_arm_servo_container",
        namespace="/",
        package="rclcpp_components",
        executable="component_container_mt",
        composable_node_descriptions=[
            ComposableNode(
                package="robot_state_publisher",
                plugin="robot_state_publisher::RobotStatePublisher",
                name="robot_state_publisher",
                parameters=[moveit_config.robot_description],
            ),
            ComposableNode(
                package="tf2_ros",
                plugin="tf2_ros::StaticTransformBroadcasterNode",
                name="static_tf2_broadcaster",
                parameters=[{"child_frame_id": "/base_link", "frame_id": "/world"}],
            ),
        ],
        output="screen",
    )
    
    # Launch separate Servo nodes for each arm
    right_servo_node = Node(
        package="moveit_servo",
        executable="servo_node_main",
        name="right_servo_node",
        namespace="right_group",
        parameters=[
            right_servo_params,
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
            moveit_config.joint_limits,
        ],
        output="screen",
    )
    
    left_servo_node = Node(
        package="moveit_servo",
        executable="servo_node_main",
        name="left_servo_node", 
        namespace="left_group",
        parameters=[
            left_servo_params,
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
            moveit_config.joint_limits,
        ],
        output="screen",
    )

    # 自动启动servo节点的服务调用
    start_right_servo = TimerAction(
        period=3.0,  # 延迟3秒等待节点完全启动
        actions=[
            ExecuteProcess(
                cmd=['ros2', 'service', 'call', '/right_group/right_servo_node/start_servo', 'std_srvs/srv/Trigger'],
                output='screen'
            )
        ]
    )
    
    start_left_servo = TimerAction(
        period=3.5,  # 延迟3.5秒，稍晚于右臂
        actions=[
            ExecuteProcess(
                cmd=['ros2', 'service', 'call', '/left_group/left_servo_node/start_servo', 'std_srvs/srv/Trigger'],
                output='screen'
            )
        ]
    )

    # 延迟启动键盘控制，确保所有节点都准备好
    delayed_keyboard_input = TimerAction(
        period=5.0,
        actions=[dual_arm_keyboard_input]
    )

    # 2. 包含 rm_driver 的 launch
    rm_driver_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(
                get_package_share_directory('rm_driver'),
                'launch',
                'dual_rm_63_driver.launch.py'
            )
        )
    )

    # 3. 包含 dual_arm_control 的 launch
    dual_arm_control_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(
                get_package_share_directory('dual_arm_control'),
                'launch',
                'dual_arm_control.launch.py'
            )
        )
    )

    return LaunchDescription(
        [
            rm_driver_launch,
            dual_arm_control_launch,
            rviz_node,
            ros2_control_node,
            #joint_state_broadcaster_spawner,
            left_arm_controller_spawner,
            right_arm_controller_spawner,
            dual_arm_controller_spawner, # Added dual_arm_controller_spawner
            move_group_node,
            right_servo_node,
            left_servo_node,
            container,
            start_right_servo,
            start_left_servo,
            delayed_keyboard_input,  # 延迟启动键盘控制
        ]
    )
