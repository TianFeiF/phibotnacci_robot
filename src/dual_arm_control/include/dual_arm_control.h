#ifndef DUAL_ARM_CONTROL_H
#define DUAL_ARM_CONTROL_H

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include <iostream>
#include "control_msgs/action/follow_joint_trajectory.hpp"
#include <sensor_msgs/msg/joint_state.hpp>
#include <std_msgs/msg/bool.hpp>
#include "rm_ros_interfaces/msg/jointpos.hpp"
#include <vector>
#include <algorithm>
#include <thread>
#include <mutex>

using namespace std;

// 单个机械臂控制器类
class SingleArmController
{
public:
    using FollowJointTrajectory = control_msgs::action::FollowJointTrajectory;
    using GoalHandleFJT = rclcpp_action::ServerGoalHandle<FollowJointTrajectory>;

    SingleArmController(rclcpp::Node* node, const std::string& arm_name, int arm_type, bool follow);
    ~SingleArmController();

    void timer_callback();

private:
    rclcpp::Node* node_;
    std::string arm_name_;
    int arm_type_;
    bool follow_;
    
    rm_ros_interfaces::msg::Jointpos joint_msg_;
    
    // Action服务器
    rclcpp_action::Server<FollowJointTrajectory>::SharedPtr action_server_;
    
    // 发布者
    rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr joint_pos_publisher_;
    
    // 订阅者
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr move_stop_sub_;
    
    // 定时器
    rclcpp::TimerBase::SharedPtr state_timer_;
    
    // 轨迹处理相关
    std::mutex trajectory_mutex_;
    bool is_executing_;
    
    // Action回调函数
    rclcpp_action::GoalResponse handle_goal(
        const rclcpp_action::GoalUUID &uuid, 
        std::shared_ptr<const FollowJointTrajectory::Goal> goal);
    rclcpp_action::CancelResponse handle_cancel(
        const std::shared_ptr<GoalHandleFJT> goal_handle);
    void execute_move(const std::shared_ptr<GoalHandleFJT> goal_handle);
    void handle_accepted(const std::shared_ptr<GoalHandleFJT> goal_handle);
    void get_move_stop_callback(std_msgs::msg::Bool::SharedPtr msg);
    
    // 轨迹插值函数
    void interpolate_trajectory(const std::shared_ptr<GoalHandleFJT> goal_handle);
};

// 双臂控制器主类
class DualArmControl : public rclcpp::Node
{
public:
    using FollowJointTrajectory = control_msgs::action::FollowJointTrajectory;
    using GoalHandleFJT = rclcpp_action::ServerGoalHandle<FollowJointTrajectory>;

    explicit DualArmControl(std::string name);
    ~DualArmControl();

private:
    std::unique_ptr<SingleArmController> left_arm_controller_;
    std::unique_ptr<SingleArmController> right_arm_controller_;
    
    // 双臂控制器的Action服务器
    rclcpp_action::Server<FollowJointTrajectory>::SharedPtr dual_arm_action_server_;
    
    // 发布者 - 分别发布到左臂、右臂和base_link
    rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr left_arm_publisher_;
    rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr right_arm_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr base_link_publisher_;
    
    // 订阅者 - 订阅停止移动命令
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr left_arm_stop_sub_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr right_arm_stop_sub_;

    // 新增：订阅单臂轨迹话题
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr left_arm_traj_sub_;
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr right_arm_traj_sub_;
    
    // 轨迹处理相关
    std::mutex trajectory_mutex_;
    bool is_executing_;
    
    // 参数
    int left_arm_type_;
    int right_arm_type_;
    bool left_follow_;
    bool right_follow_;
    
    // 双臂控制器的Action回调函数
    rclcpp_action::GoalResponse handle_dual_arm_goal(
        const rclcpp_action::GoalUUID &uuid, 
        std::shared_ptr<const FollowJointTrajectory::Goal> goal);
    rclcpp_action::CancelResponse handle_dual_arm_cancel(
        const std::shared_ptr<GoalHandleFJT> goal_handle);
    void execute_dual_arm_move(const std::shared_ptr<GoalHandleFJT> goal_handle);
    void handle_dual_arm_accepted(const std::shared_ptr<GoalHandleFJT> goal_handle);
    void get_move_stop_callback(std_msgs::msg::Bool::SharedPtr msg);
    
    // 双臂轨迹插值函数
    void interpolate_dual_arm_trajectory(const std::shared_ptr<GoalHandleFJT> goal_handle);

    // 新增：单臂轨迹回调
    void left_arm_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg);
    void right_arm_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg);
};

#endif // DUAL_ARM_CONTROL_H
