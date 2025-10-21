cmake_minimum_required(VERSION 3.8)
project(eu_motor_ui)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rviz_common REQUIRED)
find_package(rviz_ogre_vendor REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(pluginlib REQUIRED)
find_package(eu_motor_control REQUIRED)

# Test GUI
set(CMAKE_AUTOMOC ON)
add_executable(motor_test_gui
  test_gui/main.cpp
  test_gui/motor_test_widget.cpp
)

ament_target_dependencies(motor_test_gui
  rclcpp
  sensor_msgs
  std_msgs
  Qt5
  eu_motor_control
)

target_link_libraries(motor_test_gui
  Qt5::Core
  Qt5::Widgets
)

# RViz Six-Motor Plugin (new)
set(CMAKE_AUTOMOC ON)
add_library(six_motor_rviz_plugin SHARED
  six_motor_rviz_plugin/six_motor_panel.cpp
)

ament_target_dependencies(six_motor_rviz_plugin
  rclcpp
  sensor_msgs
  rviz_common
  rviz_ogre_vendor
  Qt5
  pluginlib
  eu_motor_control
)

target_link_libraries(six_motor_rviz_plugin
  Qt5::Core
  Qt5::Widgets
)

# install targets
install(TARGETS
  motor_test_gui
  DESTINATION lib/${PROJECT_NAME}
)

# install RViz plugin
install(TARGETS six_motor_rviz_plugin
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

## install new plugin description
install(FILES six_motor_rviz_plugin/plugin_description.xml
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

# Export new plugin
pluginlib_export_plugin_description_file(rviz_common six_motor_rviz_plugin/plugin_description.xml)

ament_package()
