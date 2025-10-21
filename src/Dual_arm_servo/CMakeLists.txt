cmake_minimum_required(VERSION 3.8)
project(Dual_arm_servo)

if(CMAKE_COMPILER_IS_GNUCCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(moveit_servo REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)
find_package(Dual_arm_moveit REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(control_msgs REQUIRED)

find_package(trajectory_msgs REQUIRED)
find_package(rm_ros_interfaces REQUIRED)

find_package(sensor_msgs REQUIRED)
find_package(controller_manager REQUIRED)
find_package(controller_manager_msgs REQUIRED)

# RViz plugin dependencies
find_package(rviz_common REQUIRED)
find_package(rviz_rendering REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(pluginlib REQUIRED)

set(CMAKE_AUTOMOC ON)

# moveit_configs_utils is Python package, no CMake config needed

# Single arm servo bridge node
add_executable(servo_bridge_node src/servo_bridge_node.cpp)
ament_target_dependencies(servo_bridge_node
  rclcpp
  trajectory_msgs
  rm_ros_interfaces
  sensor_msgs
)

# Dual arm servo bridge node
add_executable(dual_servo_bridge_node src/dual_servo_bridge_node.cpp)
ament_target_dependencies(dual_servo_bridge_node
  rclcpp
  trajectory_msgs
  rm_ros_interfaces
  sensor_msgs
)

# Dual arm trajectory merger node
add_executable(dual_arm_trajectory_merger src/dual_arm_trajectory_merger.cpp)
ament_target_dependencies(dual_arm_trajectory_merger
  rclcpp
  trajectory_msgs
)

# Dual arm keyboard input node
add_executable(dual_arm_keyboard_input src/dual_arm_keyboard_input.cpp)
ament_target_dependencies(dual_arm_keyboard_input
  rclcpp
  geometry_msgs
  control_msgs
)

# RViz Controller Switch Panel Plugin
add_library(controller_switch_panel SHARED src/controller_switch_panel.cpp)
target_include_directories(controller_switch_panel PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
ament_target_dependencies(controller_switch_panel
  rclcpp
  rviz_common
  rviz_rendering
  controller_manager_msgs
  pluginlib
)

# Qt5 linking
target_link_libraries(controller_switch_panel Qt5::Core Qt5::Widgets)

# Install targets
install(TARGETS
  servo_bridge_node
  dual_servo_bridge_node
  dual_arm_trajectory_merger
  dual_arm_keyboard_input
  DESTINATION lib/${PROJECT_NAME}
)

# Install RViz plugin
install(TARGETS controller_switch_panel
  EXPORT controller_switch_panel
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

# Install launch files
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}/
)

# Install config files
install(DIRECTORY config
  DESTINATION share/${PROJECT_NAME}/
)

# Install Python scripts
install(PROGRAMS
  src/servo_recovery.py
  DESTINATION lib/${PROJECT_NAME}
)

# Install controller switching scripts
install(DIRECTORY scripts/
  DESTINATION share/${PROJECT_NAME}/scripts/
  USE_SOURCE_PERMISSIONS
)

# Install plugin description
install(FILES plugin_description.xml
  DESTINATION share/${PROJECT_NAME}
)

# Export plugin
pluginlib_export_plugin_description_file(rviz_common plugin_description.xml)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
