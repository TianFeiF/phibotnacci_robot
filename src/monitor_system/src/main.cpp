#include <QtWidgets/QApplication>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <eu_motor_control/msg/operate_mode.hpp>
#include "../include/monitor_widget.h"

// Register Qt metatypes for thread-safe signal/slot connections
Q_DECLARE_METATYPE(sensor_msgs::msg::JointState::SharedPtr)
Q_DECLARE_METATYPE(eu_motor_control::msg::OperateMode::SharedPtr)

int main(int argc, char *argv[])
{
    // Register custom types for Qt signal/slot system
    qRegisterMetaType<sensor_msgs::msg::JointState::SharedPtr>("sensor_msgs::msg::JointState::SharedPtr");
    qRegisterMetaType<eu_motor_control::msg::OperateMode::SharedPtr>("eu_motor_control::msg::OperateMode::SharedPtr");
    
    // Initialize ROS2
    rclcpp::init(argc, argv);
    
    QApplication app(argc, argv);
    
    // Set application properties
    app.setApplicationName("Monitor System");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Robot Control Team");
    
    // Create and show main widget
    MonitorWidget widget;
    widget.setWindowTitle("智能监控系统 - TCP:192.168.10.122:8080 + ROS2");
    widget.resize(1000, 700);
    widget.show();
    
    int result = app.exec();
    
    // Cleanup ROS2
    rclcpp::shutdown();
    
    return result;
}
