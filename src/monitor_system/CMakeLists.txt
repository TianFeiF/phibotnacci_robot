cmake_minimum_required(VERSION 3.8)
project(monitor_system)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(eu_motor_control REQUIRED)

# Find Qt5
find_package(Qt5 REQUIRED COMPONENTS Core Widgets Network SerialPort)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Include directories
include_directories(include)

# Create executable
add_executable(monitor_gui 
  src/main.cpp
  src/monitor_widget.cpp
  src/network_monitor.cpp
  include/monitor_widget.h
  include/network_monitor.h
)

# Link libraries
target_link_libraries(monitor_gui
  Qt5::Core
  Qt5::Widgets
  Qt5::Network
  Qt5::SerialPort
)

ament_target_dependencies(monitor_gui
  rclcpp
  std_msgs
  sensor_msgs
  eu_motor_control
)

# Install targets
install(TARGETS
  monitor_gui
  DESTINATION lib/${PROJECT_NAME}
)

# Install launch files
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
