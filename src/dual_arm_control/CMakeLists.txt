cmake_minimum_required(VERSION 3.5)
project(dual_arm_control)

# Default to C++14
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(control_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rm_ros_interfaces REQUIRED)

include_directories(include)

# 创建可执行文件
add_executable(dual_arm_control 
  src/dual_arm_control.cpp
  src/single_arm_controller.cpp
  src/cubic_spline.cpp
)

ament_target_dependencies(dual_arm_control
  rclcpp
  rclcpp_action
  control_msgs
  sensor_msgs
  std_msgs
  rm_ros_interfaces
)

# 安装可执行文件
install(TARGETS dual_arm_control
  DESTINATION lib/${PROJECT_NAME})

# 安装launch文件
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
