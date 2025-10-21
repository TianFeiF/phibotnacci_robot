#include "dual_arm_control.h"
#include "cubicSpline.h"
#include <cmath>

using namespace std::chrono_literals;
using namespace std::placeholders;

SingleArmController::SingleArmController(rclcpp::Node* node, const std::string& arm_name, int arm_type, bool follow)
    : node_(node), arm_name_(arm_name), arm_type_(arm_type), follow_(follow), is_executing_(false)
{
    RCLCPP_INFO(node_->get_logger(), "初始化单臂控制器: %s", arm_name_.c_str());
    
    // 创建Action服务器
    std::string action_name = "/" + arm_name_ + "/follow_joint_trajectory";
    action_server_ = rclcpp_action::create_server<FollowJointTrajectory>(
        node_,
        action_name,
        std::bind(&SingleArmController::handle_goal, this, _1, _2),
        std::bind(&SingleArmController::handle_cancel, this, _1),
        std::bind(&SingleArmController::handle_accepted, this, _1));
    
    // 创建发布者 - 发布到对应机械臂的movej_canfd_cmd话题
    std::string pub_topic = "/" + arm_name_ + "/rm_driver/movej_canfd_cmd";
    joint_pos_publisher_ = node_->create_publisher<rm_ros_interfaces::msg::Jointpos>(pub_topic, 10);
    
    // 创建订阅者 - 订阅停止移动命令
    std::string sub_topic = "/" + arm_name_ + "/rm_driver/move_stop_cmd";
    move_stop_sub_ = node_->create_subscription<std_msgs::msg::Bool>(
        sub_topic, 10, std::bind(&SingleArmController::get_move_stop_callback, this, _1));
    
    // 创建定时器
    state_timer_ = node_->create_wall_timer(20ms, std::bind(&SingleArmController::timer_callback, this));
    
    RCLCPP_INFO(node_->get_logger(), "单臂控制器 %s 初始化完成", arm_name_.c_str());
    RCLCPP_INFO(node_->get_logger(), "Action服务器: %s", action_name.c_str());
    RCLCPP_INFO(node_->get_logger(), "发布话题: %s", pub_topic.c_str());
}

SingleArmController::~SingleArmController()
{
    RCLCPP_INFO(node_->get_logger(), "单臂控制器 %s 析构", arm_name_.c_str());
}

void SingleArmController::timer_callback()
{
    // 定时器回调 - 可用于状态检查等
}

rclcpp_action::GoalResponse SingleArmController::handle_goal(
    const rclcpp_action::GoalUUID &uuid, 
    std::shared_ptr<const FollowJointTrajectory::Goal> goal)
{
    (void)uuid;
    
    RCLCPP_INFO(node_->get_logger(), "[%s] 收到轨迹目标，包含 %zu 个路径点", 
        arm_name_.c_str(), goal->trajectory.points.size());
    
    // 检查轨迹点数量
    if (goal->trajectory.points.empty()) {
        RCLCPP_WARN(node_->get_logger(), "[%s] 轨迹为空，拒绝目标", arm_name_.c_str());
        return rclcpp_action::GoalResponse::REJECT;
    }
    
    // 检查关节数量
    if (goal->trajectory.joint_names.empty()) {
        RCLCPP_WARN(node_->get_logger(), "[%s] 关节名称为空，拒绝目标", arm_name_.c_str());
        return rclcpp_action::GoalResponse::REJECT;
    }
    
    RCLCPP_INFO(node_->get_logger(), "[%s] 接受轨迹目标", arm_name_.c_str());
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse SingleArmController::handle_cancel(
    const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    (void)goal_handle;
    RCLCPP_INFO(node_->get_logger(), "[%s] 收到取消轨迹请求", arm_name_.c_str());
    
    std::lock_guard<std::mutex> lock(trajectory_mutex_);
    is_executing_ = false;
    
    return rclcpp_action::CancelResponse::ACCEPT;
}

void SingleArmController::handle_accepted(const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    RCLCPP_INFO(node_->get_logger(), "[%s] 开始执行轨迹", arm_name_.c_str());
    
    // 在新线程中执行轨迹
    std::thread execute_thread(&SingleArmController::execute_move, this, goal_handle);
    execute_thread.detach();
}

void SingleArmController::execute_move(const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    const auto goal = goal_handle->get_goal();
    auto result = std::make_shared<FollowJointTrajectory::Result>();
    auto feedback = std::make_shared<FollowJointTrajectory::Feedback>();
    
    {
        std::lock_guard<std::mutex> lock(trajectory_mutex_);
        is_executing_ = true;
    }
    
    RCLCPP_INFO(node_->get_logger(), "[%s] 开始插值处理，原轨迹点数: %zu", 
        arm_name_.c_str(), goal->trajectory.points.size());
    
    try {
        // 调用轨迹插值函数
        interpolate_trajectory(goal_handle);
        
        // 执行成功
        result->error_code = FollowJointTrajectory::Result::SUCCESSFUL;
        result->error_string = "轨迹执行成功";
        goal_handle->succeed(result);
        
        RCLCPP_INFO(node_->get_logger(), "[%s] 轨迹执行完成", arm_name_.c_str());
        
    } catch (const std::exception& e) {
        // 执行失败
        result->error_code = FollowJointTrajectory::Result::INVALID_GOAL;
        result->error_string = std::string("轨迹执行失败: ") + e.what();
        goal_handle->abort(result);
        
        RCLCPP_ERROR(node_->get_logger(), "[%s] 轨迹执行失败: %s", arm_name_.c_str(), e.what());
    }
    
    {
        std::lock_guard<std::mutex> lock(trajectory_mutex_);
        is_executing_ = false;
    }
}

void SingleArmController::interpolate_trajectory(const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    const auto goal = goal_handle->get_goal();
    const auto& trajectory = goal->trajectory;
    
    if (trajectory.points.empty()) {
        throw std::runtime_error("轨迹点为空");
    }
    
    size_t joint_count = trajectory.joint_names.size();
    size_t point_count = trajectory.points.size();
    
    RCLCPP_INFO(node_->get_logger(), "[%s] 关节数量: %zu, 轨迹点数: %zu", 
        arm_name_.c_str(), joint_count, point_count);
    
    // 准备时间和位置数据用于插值
    std::vector<double> time_points;
    std::vector<std::vector<double>> joint_positions(joint_count);
    
    // 提取时间点和关节位置
    for (size_t i = 0; i < point_count; ++i) {
        double time_sec = trajectory.points[i].time_from_start.sec + 
                         trajectory.points[i].time_from_start.nanosec * 1e-9;
        time_points.push_back(time_sec);
        
        if (trajectory.points[i].positions.size() != joint_count) {
            throw std::runtime_error("关节位置数量不匹配");
        }
        
        for (size_t j = 0; j < joint_count; ++j) {
            joint_positions[j].push_back(trajectory.points[i].positions[j]);
        }
    }
    
    // 计算插值间隔
    double total_time = time_points.back() - time_points.front();
    double dt = 0.02; // 20ms间隔
    size_t interpolated_points = static_cast<size_t>(total_time / dt) + 1;
    
    RCLCPP_INFO(node_->get_logger(), "[%s] 总时间: %.3fs, 插值后点数: %zu", 
        arm_name_.c_str(), total_time, interpolated_points);
    
    // 为每个关节进行三次样条插值
    std::vector<cubicSpline> splines(joint_count);
    std::vector<std::vector<double>> interpolated_positions(joint_count);
    
    for (size_t j = 0; j < joint_count; ++j) {
        // 初始化样条插值
        if (!splines[j].loadData(time_points.data(), joint_positions[j].data(), 
                                point_count, 0.0, 0.0, cubicSpline::BoundType_Second_Derivative)) {
            throw std::runtime_error("样条插值初始化失败");
        }
        
        interpolated_positions[j].reserve(interpolated_points);
    }
    
    // 生成插值点并发布
    for (size_t i = 0; i < interpolated_points; ++i) {
        double t = time_points.front() + i * dt;
        
        rm_ros_interfaces::msg::Jointpos joint_msg;
        joint_msg.joint.resize(joint_count);
        
        // 为每个关节计算插值位置
        for (size_t j = 0; j < joint_count; ++j) {
            double pos;
            if (!splines[j].getYbyX(t, pos)) {
                // 如果插值失败，使用最近的已知值
                if (i == 0) {
                    pos = joint_positions[j].front();
                } else {
                    pos = interpolated_positions[j].back();
                }
            }
            joint_msg.joint[j] = pos;
            interpolated_positions[j].push_back(pos);
        }
        
        // 发布关节位置
        joint_pos_publisher_->publish(joint_msg);
        
        // 发送反馈
        if (i % 10 == 0) { // 每200ms发送一次反馈
            auto feedback = std::make_shared<FollowJointTrajectory::Feedback>();
            feedback->joint_names = trajectory.joint_names;
            feedback->actual.positions = std::vector<double>(joint_msg.joint.begin(), joint_msg.joint.end());
            feedback->actual.time_from_start.sec = static_cast<int32_t>(t);
            feedback->actual.time_from_start.nanosec = static_cast<uint32_t>((t - static_cast<int32_t>(t)) * 1e9);
            goal_handle->publish_feedback(feedback);
        }
        
        // 检查是否被取消
        if (goal_handle->is_canceling()) {
            RCLCPP_INFO(node_->get_logger(), "[%s] 轨迹执行被取消", arm_name_.c_str());
            return;
        }
        
        // 等待下一个时间步
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    
    RCLCPP_INFO(node_->get_logger(), "[%s] 轨迹插值和发布完成", arm_name_.c_str());
}

void SingleArmController::get_move_stop_callback(std_msgs::msg::Bool::SharedPtr msg)
{
    if (msg->data) {
        RCLCPP_WARN(node_->get_logger(), "[%s] 收到停止移动命令", arm_name_.c_str());
        std::lock_guard<std::mutex> lock(trajectory_mutex_);
        is_executing_ = false;
    }
}
