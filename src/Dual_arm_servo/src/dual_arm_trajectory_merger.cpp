#include <rclcpp/rclcpp.hpp>
#include <trajectory_msgs/msg/joint_trajectory.hpp>
#include <memory>
#include <mutex>

class DualArmTrajectoryMerger : public rclcpp::Node
{
public:
    DualArmTrajectoryMerger() : Node("dual_arm_trajectory_merger")
    {
        // 订阅右臂servo输出
        right_trajectory_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
            "/right_group/right_arm_trajectory",
            10,
            std::bind(&DualArmTrajectoryMerger::right_trajectory_callback, this, std::placeholders::_1));
        
        // 订阅左臂servo输出
        left_trajectory_sub_ = this->create_subscription<trajectory_msgs::msg::JointTrajectory>(
            "/left_group/left_arm_trajectory",
            10,
            std::bind(&DualArmTrajectoryMerger::left_trajectory_callback, this, std::placeholders::_1));
        
        // 发布给统一控制器
        unified_trajectory_pub_ = this->create_publisher<trajectory_msgs::msg::JointTrajectory>(
            "/dual_arm_controller/joint_trajectory", 10);
        
        // 初始化关节名称
        all_joint_names_ = {
            "base_link_follow_joint",
            "left_joint_1", "left_joint_2", "left_joint_3", "left_joint_4", "left_joint_5", "left_joint_6",
            "right_joint_1", "right_joint_2", "right_joint_3", "right_joint_4", "right_joint_5", "right_joint_6"
        };
        
        // 初始化关节数量
        num_joints_ = all_joint_names_.size();
        
        RCLCPP_INFO(this->get_logger(), "Dual arm trajectory merger initialized");
    }

private:
    void right_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        last_right_trajectory_ = msg;
        merge_and_publish();
    }
    
    void left_trajectory_callback(const trajectory_msgs::msg::JointTrajectory::SharedPtr msg)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        last_left_trajectory_ = msg;
        merge_and_publish();
    }
    
    void merge_and_publish()
    {
        // 创建合并后的轨迹消息
        auto merged_trajectory = std::make_unique<trajectory_msgs::msg::JointTrajectory>();
        merged_trajectory->header.stamp = this->get_clock()->now();
        merged_trajectory->header.frame_id = "base_link";
        merged_trajectory->joint_names = all_joint_names_;
        
        // 初始化关节位置数组
        std::vector<double> positions(num_joints_, 0.0);
        std::vector<double> velocities(num_joints_, 0.0);
        
        // 合并右臂轨迹
        if (last_right_trajectory_ && !last_right_trajectory_->points.empty()) {
            const auto& right_point = last_right_trajectory_->points.back();
            for (size_t i = 0; i < last_right_trajectory_->joint_names.size(); ++i) {
                const std::string& joint_name = last_right_trajectory_->joint_names[i];
                auto it = std::find(all_joint_names_.begin(), all_joint_names_.end(), joint_name);
                if (it != all_joint_names_.end()) {
                    size_t index = std::distance(all_joint_names_.begin(), it);
                    if (i < right_point.positions.size()) {
                        positions[index] = right_point.positions[i];
                    }
                    if (i < right_point.velocities.size()) {
                        velocities[index] = right_point.velocities[i];
                    }
                }
            }
        }
        
        // 合并左臂轨迹
        if (last_left_trajectory_ && !last_left_trajectory_->points.empty()) {
            const auto& left_point = last_left_trajectory_->points.back();
            for (size_t i = 0; i < last_left_trajectory_->joint_names.size(); ++i) {
                const std::string& joint_name = last_left_trajectory_->joint_names[i];
                auto it = std::find(all_joint_names_.begin(), all_joint_names_.end(), joint_name);
                if (it != all_joint_names_.end()) {
                    size_t index = std::distance(all_joint_names_.begin(), it);
                    if (i < left_point.positions.size()) {
                        positions[index] = left_point.positions[i];
                    }
                    if (i < left_point.velocities.size()) {
                        velocities[index] = left_point.velocities[i];
                    }
                }
            }
        }
        
        // 创建轨迹点
        trajectory_msgs::msg::JointTrajectoryPoint point;
        point.positions = positions;
        point.velocities = velocities;
        point.time_from_start = rclcpp::Duration::from_seconds(0.1);
        
        merged_trajectory->points.push_back(point);
        
        // 发布合并后的轨迹
        unified_trajectory_pub_->publish(std::move(merged_trajectory));
    }
    
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr right_trajectory_sub_;
    rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr left_trajectory_sub_;
    rclcpp::Publisher<trajectory_msgs::msg::JointTrajectory>::SharedPtr unified_trajectory_pub_;
    
    trajectory_msgs::msg::JointTrajectory::SharedPtr last_right_trajectory_;
    trajectory_msgs::msg::JointTrajectory::SharedPtr last_left_trajectory_;
    
    std::vector<std::string> all_joint_names_;
    size_t num_joints_;
    std::mutex mutex_;
};

int main(int argc, char* argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<DualArmTrajectoryMerger>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
} 