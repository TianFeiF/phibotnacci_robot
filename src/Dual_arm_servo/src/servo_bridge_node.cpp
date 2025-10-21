#include <rclcpp/rclcpp.hpp>
#include <trajectory_msgs/msg/joint_trajectory.hpp>
#include <rm_ros_interfaces/msg/jointpos.hpp>
#include <sensor_msgs/msg/joint_state.hpp>

class ServoToRealRobot : public rclcpp::Node
{
public:
    ServoToRealRobot() : Node("servo_to_real_robot")
    {
        // Declare parameter for arm selection
        this->declare_parameter("target_arm", "right");
        std::string target_arm = this->get_parameter("target_arm").as_string();
        
        // Build topic names based on target arm
        std::string trajectory_topic;
        if (target_arm == "right") {
            trajectory_topic = "/right_arm_plan_group_controller/joint_trajectory";
            RCLCPP_INFO(this->get_logger(), "Configured for RIGHT ARM control");
        } else if (target_arm == "left") {
            trajectory_topic = "/left_arm_plan_group_controller/joint_trajectory";
            RCLCPP_INFO(this->get_logger(), "Configured for LEFT ARM control");
        } else {
            RCLCPP_ERROR(this->get_logger(), "Invalid arm selection: %s. Using right arm as default.", target_arm.c_str());
            trajectory_topic = "/right_arm_plan_group_controller/joint_trajectory";
            target_arm = "right";
        }
        
        target_arm_ = target_arm;
        
        // 订阅MoveIt Servo输出的轨迹命令
        trajectory_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
            trajectory_topic,
            10,
            std::bind(&ServoToRealRobot::trajectory_callback, this, std::placeholders::_1));
        
        // 发布给真实机械臂的命令
        joint_cmd_pub_ = this->create_publisher<rm_ros_interfaces::msg::Jointpos>(
            "/rm_driver/movej_canfd_cmd", 10);
        
        // 订阅当前关节状态
        joint_state_sub_ = this->create_subscription<sensor_msgs::msg::JointState>(
            "/joint_states",
            10,
            std::bind(&ServoToRealRobot::joint_state_callback, this, std::placeholders::_1));
        
        RCLCPP_INFO(this->get_logger(), "Servo to real robot bridge started");
        RCLCPP_INFO(this->get_logger(), "Subscribing to: %s", trajectory_topic.c_str());
        RCLCPP_INFO(this->get_logger(), "Publishing to: /rm_driver/movej_canfd_cmd");
    }

private:
    void trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
    {
        if (msg->points.empty())
        {
            RCLCPP_WARN(this->get_logger(), "Received empty trajectory");
            return;
        }
        
        // 获取最后一个轨迹点的位置
        const auto& last_point = msg->points.back();
        
        if (last_point.positions.size() != 6)
        {
            RCLCPP_WARN(this->get_logger(), "Expected 6 joint positions, got %zu", 
                       last_point.positions.size());
            return;
        }
        
        // 创建Jointpos消息
        auto joint_cmd = rm_ros_interfaces::msg::Jointpos();
        joint_cmd.joint.resize(6);
        
        // 复制关节位置 - 根据目标臂调整符号
        // 注意：这里的符号调整可能需要根据实际机械臂的运动学进行调整
        for (size_t i = 0; i < 6; ++i)
        {
            if (target_arm_ == "right") {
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
                // 这里暂时使用与右臂相同的映射，实际使用时可能需要调整
                if(i == 4 || i == 0 || i == 3 || i == 5)
                {
                    joint_cmd.joint[i] = -static_cast<float>(last_point.positions[i]);
                }
                else
                {
                    joint_cmd.joint[i] = static_cast<float>(last_point.positions[i]);
                }
            }
        }
        
        // 设置其他参数
        joint_cmd.follow = false;  // 不跟随模式
        joint_cmd.expand = 0.0;    // 扩展参数
        joint_cmd.dof = 6;         // 6自由度
        
        // 发布命令
        joint_cmd_pub_->publish(joint_cmd);
        
        RCLCPP_DEBUG(this->get_logger(), 
                    "[%s ARM] Published joint command: [%.3f, %.3f, %.3f, %.3f, %.3f, %.3f]",
                    target_arm_.c_str(),
                    joint_cmd.joint[0], joint_cmd.joint[1], joint_cmd.joint[2],
                    joint_cmd.joint[3], joint_cmd.joint[4], joint_cmd.joint[5]);
    }
    
    void joint_state_callback(const sensor_msgs::msg::JointState::SharedPtr msg)
    {
        // 存储当前关节状态，用于调试或安全检查
        current_joint_states_ = msg;
    }

    std::string target_arm_;
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr trajectory_sub_;
    rclcpp::Publisher<rm_ros_interfaces::msg::Jointpos>::SharedPtr joint_cmd_pub_;
    rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr joint_state_sub_;
    sensor_msgs::msg::JointState::SharedPtr current_joint_states_;
};

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ServoToRealRobot>());
    rclcpp::shutdown();
    return 0;
} 