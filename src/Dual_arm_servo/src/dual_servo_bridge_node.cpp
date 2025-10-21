#include <rclcpp/rclcpp.hpp>
#include <trajectory_msgs/msg/joint_trajectory.hpp>
#include <rm_ros_interfaces/msg/jointpos.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <memory>

class DualArmServoToRealRobot : public rclcpp::Node
{
public:
    DualArmServoToRealRobot() : Node("dual_servo_to_real_robot")
    {
        // 声明参数
        this->declare_parameter("enable_coordination", false);
        this->declare_parameter("safety_check", true);
        
        enable_coordination_ = this->get_parameter("enable_coordination").as_bool();
        safety_check_ = this->get_parameter("safety_check").as_bool();
        
        // 订阅右臂MoveIt Servo输出的轨迹命令
        right_trajectory_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
            "/right_arm/right_servo_node/joint_trajectory",
            10,
            std::bind(&DualArmServoToRealRobot::right_trajectory_callback, this, std::placeholders::_1));
        
        // 订阅左臂MoveIt Servo输出的轨迹命令  
        left_trajectory_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
            "/left_arm/left_servo_node/joint_trajectory",
            10,
            std::bind(&DualArmServoToRealRobot::left_trajectory_callback, this, std::placeholders::_1));
        
        // 发布给真实机械臂的命令 - 右臂
        right_joint_cmd_pub_ = this->create_publisher<rm_ros_interfaces::msg::Jointpos>(
            "/right_arm_plan_group_controller/joint_trajectory", 10);
            
        // 发布给真实机械臂的命令 - 左臂
        left_joint_cmd_pub_ = this->create_publisher<rm_ros_interfaces::msg::Jointpos>(
            "/left_arm_plan_group_controller/joint_trajectory", 10);
        
        // 订阅当前关节状态
        joint_state_sub_ = this->create_subscription<sensor_msgs::msg::JointState>(
            "/joint_states",
            10,
            std::bind(&DualArmServoToRealRobot::joint_state_callback, this, std::placeholders::_1));
        
        RCLCPP_INFO(this->get_logger(), "Dual arm servo to real robot bridge started");
        RCLCPP_INFO(this->get_logger(), "Coordination mode: %s", enable_coordination_ ? "ENABLED" : "DISABLED");
        RCLCPP_INFO(this->get_logger(), "Safety check: %s", safety_check_ ? "ENABLED" : "DISABLED");
        RCLCPP_INFO(this->get_logger(), "Subscribing to right arm: /right_arm/right_servo_node/joint_trajectory");
        RCLCPP_INFO(this->get_logger(), "Subscribing to left arm: /left_arm/left_servo_node/joint_trajectory");
        RCLCPP_INFO(this->get_logger(), "Publishing to right arm: /right_arm_plan_group_controller/joint_trajectory");
        RCLCPP_INFO(this->get_logger(), "Publishing to left arm: /left_arm_plan_group_controller/joint_trajectory");
    }

private:
    void right_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
    {
        process_trajectory_command(msg, "right", right_joint_cmd_pub_);
    }
    
    void left_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
    {
        process_trajectory_command(msg, "left", left_joint_cmd_pub_);
    }
    
    void process_trajectory_command(
        const trajectory_msgs::msg::JointTrajectory::SharedPtr msg,
        const std::string& arm_name,
        rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr publisher)
    {
        if (msg->points.empty())
        {
            RCLCPP_WARN(this->get_logger(), "[%s ARM] Received empty trajectory", arm_name.c_str());
            return;
        }
        
        // 获取最后一个轨迹点的位置
        const auto& last_point = msg->points.back();
        
        if (last_point.positions.size() != 6)
        {
            RCLCPP_WARN(this->get_logger(), "[%s ARM] Expected 6 joint positions, got %zu", 
                       arm_name.c_str(), last_point.positions.size());
            return;
        }
        
        // 安全检查
        if (safety_check_ && !safety_check_joints(last_point.positions, arm_name))
        {
            RCLCPP_WARN(this->get_logger(), "[%s ARM] Safety check failed, command rejected", arm_name.c_str());
            return;
        }
        
        // 创建Jointpos消息
        auto joint_cmd = rm_ros_interfaces::msg::Jointpos();
        joint_cmd.joint.resize(6);
        
        // 复制关节位置 - 根据臂进行符号调整
        for (size_t i = 0; i < 6; ++i)
        {
            if (arm_name == "right") {
                // 右臂的符号调整
                if(i == 4 || i == 0 || i == 3 || i == 5)
                {
                    joint_cmd.joint[i] = -static_cast<float>(last_point.positions[i]);
                }
                else
                {
                    joint_cmd.joint[i] = static_cast<float>(last_point.positions[i]);
                }
            } else {
                // 左臂的符号调整 - 可能需要不同的映射
                // 这里根据实际机械臂的运动学进行调整
                if(i == 4 || i == 0 || i == 3 || i == 5)
                {
                    joint_cmd.joint[i] = static_cast<float>(last_point.positions[i]); // 左臂可能需要不同的符号
                }
                else
                {
                    joint_cmd.joint[i] = -static_cast<float>(last_point.positions[i]);
                }
            }
        }
        
        // 设置其他参数
        joint_cmd.follow = false;  // 不跟随模式
        joint_cmd.expand = 0.0;    // 扩展参数
        joint_cmd.dof = 6;         // 6自由度
        
        // 协调模式检查
        if (enable_coordination_ && !coordination_check(joint_cmd, arm_name))
        {
            RCLCPP_WARN(this->get_logger(), "[%s ARM] Coordination check failed", arm_name.c_str());
            return;
        }
        
        // 发布命令
        publisher->publish(joint_cmd);
        
        // 更新最后的命令时间
        if (arm_name == "right") {
            last_right_command_time_ = this->get_clock()->now();
        } else {
            last_left_command_time_ = this->get_clock()->now();
        }
        
        RCLCPP_DEBUG(this->get_logger(), 
                    "[%s ARM] Published joint command: [%.3f, %.3f, %.3f, %.3f, %.3f, %.3f]",
                    arm_name.c_str(),
                    joint_cmd.joint[0], joint_cmd.joint[1], joint_cmd.joint[2],
                    joint_cmd.joint[3], joint_cmd.joint[4], joint_cmd.joint[5]);
    }
    
    bool safety_check_joints(const std::vector<double>& positions, const std::string& arm_name)
    {
        // 简单的关节限制检查
        // 实际使用时应该根据具体机械臂的关节限制来设置
        const double max_joint_angle = 3.14159;  // 180度
        const double min_joint_angle = -3.14159; // -180度
        
        for (size_t i = 0; i < positions.size(); ++i)
        {
            if (positions[i] > max_joint_angle || positions[i] < min_joint_angle)
            {
                RCLCPP_ERROR(this->get_logger(), 
                           "[%s ARM] Joint %zu angle %.3f exceeds limits [%.3f, %.3f]",
                           arm_name.c_str(), i, positions[i], min_joint_angle, max_joint_angle);
                return false;
            }
        }
        
        return true;
    }
    
    bool coordination_check(const rm_ros_interfaces::msg::Jointpos& command, const std::string& arm_name)
    {
        // 这里可以实现双臂协调逻辑
        // 例如：检查双臂是否会碰撞，或者确保双臂的运动是同步的
        
        // 简单的时间同步检查
        auto now = this->get_clock()->now();
        auto time_diff = std::abs((last_right_command_time_ - last_left_command_time_).seconds());
        
        if (time_diff > 0.1) // 100ms的时间窗口
        {
            RCLCPP_DEBUG(this->get_logger(), 
                       "Arms not synchronized, time difference: %.3f seconds", time_diff);
        }
        
        return true; // 暂时总是返回true
    }
    
    void joint_state_callback(const sensor_msgs::msg::JointState::SharedPtr msg)
    {
        // 存储当前关节状态，用于协调和安全检查
        current_joint_states_ = msg;
    }

    // 参数
    bool enable_coordination_;
    bool safety_check_;
    
    // 订阅者
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr right_trajectory_sub_;
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr left_trajectory_sub_;
    rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr joint_state_sub_;
    
    // 发布者
    rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr right_joint_cmd_pub_;
    rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr left_joint_cmd_pub_;
    
    // 状态信息
    sensor_msgs::msg::JointState::SharedPtr current_joint_states_;
    rclcpp::Time last_right_command_time_;
    rclcpp::Time last_left_command_time_;
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<DualArmServoToRealRobot>());
    rclcpp::shutdown();
    return 0;
} 