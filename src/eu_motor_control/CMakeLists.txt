cmake_minimum_required(VERSION 3.8)
project(eu_motor_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

# Generate custom messages
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/OperateMode.msg"
  "msg/EmergencyControl.msg"
  DEPENDENCIES std_msgs
)

# include directories
include_directories(include)

# add library path
link_directories(${CMAKE_CURRENT_SOURCE_DIR}/lib)

# add executable
add_executable(eu_motor_controller_node src/eu_motor_controller_node.cpp)

# target dependencies
ament_target_dependencies(eu_motor_controller_node
  rclcpp
  sensor_msgs
  std_msgs
)

# Add dependency on generated messages
rosidl_target_interfaces(eu_motor_controller_node ${PROJECT_NAME} "rosidl_typesupport_cpp")

# link libraries
target_link_libraries(eu_motor_controller_node
  eu_ethercat
  soem
  cyhcs_log
  pthread
)

# install targets
install(TARGETS
  eu_motor_controller_node
  DESTINATION lib/${PROJECT_NAME}
)

# install include directory
install(DIRECTORY include/
  DESTINATION include/
)

# install launch files
install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch/
)

# install config files  
install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config/
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()