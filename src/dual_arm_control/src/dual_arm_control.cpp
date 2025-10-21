#include "dual_arm_control.h"
#include "cubicSpline.h"

DualArmControl::DualArmControl(std::string name) : Node(name), is_executing_(false)
{
    // 声明参数
    this->declare_parameter("left_arm_type", 63);
    this->declare_parameter("right_arm_type", 63);
    this->declare_parameter("left_follow", false);
    this->declare_parameter("right_follow", false);
    
    // 获取参数
    this->get_parameter("left_arm_type", left_arm_type_);
    this->get_parameter("right_arm_type", right_arm_type_);
    this->get_parameter("left_follow", left_follow_);
    this->get_parameter("right_follow", right_follow_);
    
    RCLCPP_INFO(this->get_logger(), "双臂控制器启动:");
    RCLCPP_INFO(this->get_logger(), "左臂类型: %d, 跟随模式: %s", 
        left_arm_type_, left_follow_ ? "高跟随" : "低跟随");
    RCLCPP_INFO(this->get_logger(), "右臂类型: %d, 跟随模式: %s", 
        right_arm_type_, right_follow_ ? "高跟随" : "低跟随");
    
    // 创建左右臂控制器 (用于单臂模式)
    left_arm_controller_ = std::make_unique<SingleArmController>(
        this, "left_arm_controller", left_arm_type_, left_follow_);
    right_arm_controller_ = std::make_unique<SingleArmController>(
        this, "right_arm_controller", right_arm_type_, right_follow_);
    
    // 创建双臂控制器的Action服务器
    dual_arm_action_server_ = rclcpp_action::create_server<FollowJointTrajectory>(
        this,
        "/dual_arm_controller/follow_joint_trajectory",
        std::bind(&DualArmControl::handle_dual_arm_goal, this, std::placeholders::_1, std::placeholders::_2),
        std::bind(&DualArmControl::handle_dual_arm_cancel, this, std::placeholders::_1),
        std::bind(&DualArmControl::handle_dual_arm_accepted, this, std::placeholders::_1));
    
    // 创建发布者 - 分别发布到左臂、右臂和base_link_follow_joint
    left_arm_publisher_ = this->create_publisher<rm_ros_interfaces::msg::Jointpos>(
        "/left_arm_controller/rm_driver/movej_canfd_cmd", 10);
    right_arm_publisher_ = this->create_publisher<rm_ros_interfaces::msg::Jointpos>(
        "/right_arm_controller/rm_driver/movej_canfd_cmd", 10);
    base_link_publisher_ = this->create_publisher<sensor_msgs::msg::JointState>(
        "/motor_control/motor_ccmd", 10);
    
    // 创建订阅者 - 订阅停止移动命令
    left_arm_stop_sub_ = this->create_subscription<std_msgs::msg::Bool>(
        "/left_arm_controller/rm_driver/move_stop_cmd", 10,
        std::bind(&DualArmControl::get_move_stop_callback, this, std::placeholders::_1));
    right_arm_stop_sub_ = this->create_subscription<std_msgs::msg::Bool>(
        "/right_arm_controller/rm_driver/move_stop_cmd", 10,
        std::bind(&DualArmControl::get_move_stop_callback, this, std::placeholders::_1));

    // 新增：订阅单臂轨迹话题
    left_arm_traj_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
        "/left_arm_controller/joint_trajectory", 10,
        std::bind(&DualArmControl::left_arm_trajectory_callback, this, std::placeholders::_1));
    right_arm_traj_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
        "/right_arm_controller/joint_trajectory", 10,
        std::bind(&DualArmControl::right_arm_trajectory_callback, this, std::placeholders::_1));
    
    RCLCPP_INFO(this->get_logger(), "双臂控制器初始化完成");
}

DualArmControl::~DualArmControl()
{
    RCLCPP_INFO(this->get_logger(), "双臂控制器关闭");
}

// 双臂控制器的Action回调函数
rclcpp_action::GoalResponse DualArmControl::handle_dual_arm_goal(
    const rclcpp_action::GoalUUID &uuid, 
    std::shared_ptr<const FollowJointTrajectory::Goal> goal)
{
    (void)uuid;
    
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 收到轨迹目标，包含 %zu 个路径点", 
        goal->trajectory.points.size());
    
    // 检查轨迹点数量
    if (goal->trajectory.points.empty()) {
        RCLCPP_WARN(this->get_logger(), "[双臂控制器] 轨迹为空，拒绝目标");
        return rclcpp_action::GoalResponse::REJECT;
    }
    
    // 检查关节数量 (应该是13个关节)
    if (goal->trajectory.joint_names.size() != 13) {
        RCLCPP_WARN(this->get_logger(), "[双臂控制器] 关节数量不正确，期望13个，实际%zu个，拒绝目标", 
            goal->trajectory.joint_names.size());
        return rclcpp_action::GoalResponse::REJECT;
    }
    
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 接受轨迹目标");
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse DualArmControl::handle_dual_arm_cancel(
    const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    (void)goal_handle;
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 收到取消轨迹请求");
    
    std::lock_guard<std::mutex> lock(trajectory_mutex_);
    is_executing_ = false;
    
    return rclcpp_action::CancelResponse::ACCEPT;
}

void DualArmControl::handle_dual_arm_accepted(const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 开始执行轨迹");
    
    // 在新线程中执行轨迹
    std::thread execute_thread(&DualArmControl::execute_dual_arm_move, this, goal_handle);
    execute_thread.detach();
}

void DualArmControl::execute_dual_arm_move(const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    const auto goal = goal_handle->get_goal();
    auto result = std::make_shared<FollowJointTrajectory::Result>();
    auto feedback = std::make_shared<FollowJointTrajectory::Feedback>();
    
    {
        std::lock_guard<std::mutex> lock(trajectory_mutex_);
        is_executing_ = true;
    }
    
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 开始插值处理，原轨迹点数: %zu", 
        goal->trajectory.points.size());
    
    try {
        // 调用双臂轨迹插值函数
        interpolate_dual_arm_trajectory(goal_handle);
        
        // 执行成功
        result->error_code = FollowJointTrajectory::Result::SUCCESSFUL;
        result->error_string = "双臂轨迹执行成功";
        goal_handle->succeed(result);
        
        RCLCPP_INFO(this->get_logger(), "[双臂控制器] 轨迹执行完成");
        
    } catch (const std::exception& e) {
        // 执行失败
        result->error_code = FollowJointTrajectory::Result::INVALID_GOAL;
        result->error_string = std::string("双臂轨迹执行失败: ") + e.what();
        goal_handle->abort(result);
        
        RCLCPP_ERROR(this->get_logger(), "[双臂控制器] 轨迹执行失败: %s", e.what());
    }
    
    {
        std::lock_guard<std::mutex> lock(trajectory_mutex_);
        is_executing_ = false;
    }
}

void DualArmControl::interpolate_dual_arm_trajectory(const std::shared_ptr<GoalHandleFJT> goal_handle)
{
    const auto goal = goal_handle->get_goal();
    const auto& trajectory = goal->trajectory;
    
    if (trajectory.points.empty()) {
        throw std::runtime_error("轨迹点为空");
    }
    
    size_t joint_count = trajectory.joint_names.size();
    size_t point_count = trajectory.points.size();
    
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 关节数量: %zu, 轨迹点数: %zu", 
        joint_count, point_count);
    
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
    
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 总时间: %.3fs, 插值后点数: %zu", 
        total_time, interpolated_points);
    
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
        
        // 创建消息容器
        sensor_msgs::msg::JointState base_msg;
        rm_ros_interfaces::msg::Jointpos left_arm_msg;
        rm_ros_interfaces::msg::Jointpos right_arm_msg;
        
        base_msg.name.push_back("motor_1");
        base_msg.position.resize(1);
        left_arm_msg.joint.resize(6);
        right_arm_msg.joint.resize(6);
        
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
            interpolated_positions[j].push_back(pos);
            
            // 根据关节名称分配到对应的消息
            const std::string& joint_name = trajectory.joint_names[j];
            if (joint_name == "base_link_follow_joint") {
                base_msg.position[0] = pos;
            } else if (joint_name.find("left_") == 0) {
                // 左臂关节 (left_joint_1 -> left_joint_6)
                if (joint_name == "left_joint_1") left_arm_msg.joint[0] = pos;
                else if (joint_name == "left_joint_2") left_arm_msg.joint[1] = pos;
                else if (joint_name == "left_joint_3") left_arm_msg.joint[2] = pos;
                else if (joint_name == "left_joint_4") left_arm_msg.joint[3] = pos;
                else if (joint_name == "left_joint_5") left_arm_msg.joint[4] = pos;
                else if (joint_name == "left_joint_6") left_arm_msg.joint[5] = pos;
            } else if (joint_name.find("right_") == 0) {
                // 右臂关节 (right_joint_1 -> right_joint_6)
                if (joint_name == "right_joint_1") right_arm_msg.joint[0] = pos;
                else if (joint_name == "right_joint_2") right_arm_msg.joint[1] = pos;
                else if (joint_name == "right_joint_3") right_arm_msg.joint[2] = pos;
                else if (joint_name == "right_joint_4") right_arm_msg.joint[3] = pos;
                else if (joint_name == "right_joint_5") right_arm_msg.joint[4] = pos;
                else if (joint_name == "right_joint_6") right_arm_msg.joint[5] = pos;
            }
        }
        
        // 发布关节位置到对应的话题
        base_link_publisher_->publish(base_msg);
        left_arm_publisher_->publish(left_arm_msg);
        right_arm_publisher_->publish(right_arm_msg);
        
        // 发送反馈
        if (i % 10 == 0) { // 每200ms发送一次反馈
            auto feedback = std::make_shared<FollowJointTrajectory::Feedback>();
            feedback->joint_names = trajectory.joint_names;
            feedback->actual.positions.resize(joint_count);
            for (size_t j = 0; j < joint_count; ++j) {
                feedback->actual.positions[j] = interpolated_positions[j].back();
            }
            feedback->actual.time_from_start.sec = static_cast<int32_t>(t);
            feedback->actual.time_from_start.nanosec = static_cast<uint32_t>((t - static_cast<int32_t>(t)) * 1e9);
            goal_handle->publish_feedback(feedback);
        }
        
        // 检查是否被取消
        if (goal_handle->is_canceling()) {
            RCLCPP_INFO(this->get_logger(), "[双臂控制器] 轨迹执行被取消");
            return;
        }
        
        // 等待下一个时间步
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    
    RCLCPP_INFO(this->get_logger(), "[双臂控制器] 轨迹插值和发布完成");
}

void DualArmControl::get_move_stop_callback(std_msgs::msg::Bool::SharedPtr msg)
{
    if (msg->data) {
        RCLCPP_WARN(this->get_logger(), "[双臂控制器] 收到停止移动命令");
        std::lock_guard<std::mutex> lock(trajectory_mutex_);
        is_executing_ = false;
    }
}

// 新增：单臂轨迹回调实现
void DualArmControl::left_arm_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
{
    if (!msg || msg->points.empty()) return;
    // 只取第一个点（可根据需要遍历所有点）
    const auto& pt = msg->points.front();
    rm_ros_interfaces::msg::Jointpos joint_msg;
    joint_msg.joint.resize(pt.positions.size());
    for (size_t i = 0; i < pt.positions.size(); ++i) {
        joint_msg.joint[i] = pt.positions[i];
    }
    left_arm_publisher_->publish(joint_msg);
}

void DualArmControl::right_arm_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
{
    if (!msg || msg->points.empty()) return;
    // 只取第一个点（可根据需要遍历所有点）
    const auto& pt = msg->points.front();
    rm_ros_interfaces::msg::Jointpos joint_msg;
    joint_msg.joint.resize(pt.positions.size());
    for (size_t i = 0; i < pt.positions.size(); ++i) {
        joint_msg.joint[i] = pt.positions[i];
    }
    right_arm_publisher_->publish(joint_msg);
}

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    
    auto node = std::make_shared<DualArmControl>("dual_arm_control");
    
    // 使用多线程执行器以支持并行处理
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    
    RCLCPP_INFO(node->get_logger(), "开始运行双臂控制器");
    
    executor.spin();
    
    rclcpp::shutdown();
    return 0;
}
