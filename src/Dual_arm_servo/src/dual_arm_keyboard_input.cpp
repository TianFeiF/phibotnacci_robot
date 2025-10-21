/*********************************************************************
 * Software License Agreement (BSD License)
 *
 *  Copyright (c) 2021, PickNik LLC
 *  All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions
 *  are met:
 *
 *   * Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *   * Redistributions in binary form must reproduce the above
 *     copyright notice, this list of conditions and the following
 *     disclaimer in the documentation and/or other materials provided
 *     with the distribution.
 *   * Neither the name of PickNik LLC nor the names of its
 *     contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 *  FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 *  COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 *  INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 *  BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 *  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 *  CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 *  LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 *  ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 *  POSSIBILITY OF SUCH DAMAGE.
 *********************************************************************/

/*      Title     : dual_arm_keyboard_input.cpp
 *      Project   : robot_test_servo
 *      Created   : 2024
 *      Author    : Modified for dual arm robot_test
 */

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <control_msgs/msg/joint_jog.hpp>

#include <signal.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include <thread>
#include <regex>

// Define used keys
#define KEYCODE_RIGHT 0x43
#define KEYCODE_LEFT 0x44
#define KEYCODE_UP 0x41
#define KEYCODE_DOWN 0x42
#define KEYCODE_PERIOD 0x2E
#define KEYCODE_SEMICOLON 0x3B
#define KEYCODE_1 0x31
#define KEYCODE_2 0x32
#define KEYCODE_3 0x33
#define KEYCODE_4 0x34
#define KEYCODE_5 0x35
#define KEYCODE_6 0x36
#define KEYCODE_7 0x37
#define KEYCODE_8 0x38
#define KEYCODE_9 0x39
#define KEYCODE_Q 0x71
#define KEYCODE_W 0x77
#define KEYCODE_E 0x65
#define KEYCODE_R 0x72
#define KEYCODE_T 0x74  // Toggle between arms
#define KEYCODE_S 0x73  // Switch control mode

// Control modes
enum class ControlMode {
    RIGHT_ARM_ONLY,
    LEFT_ARM_ONLY,
    DUAL_ARM_SYNC,
    DUAL_ARM_MIRROR
};

// Some constants used in the Servo Teleop demo
const size_t ROS_QUEUE_SIZE = 10;
const std::string RIGHT_EEF_FRAME_ID = "right_link_6";
const std::string LEFT_EEF_FRAME_ID = "left_link_6";
const std::string BASE_FRAME_ID = "base_link";

// A class for reading the key inputs from the terminal
class KeyboardReader
{
public:
  KeyboardReader() : kfd(0)
  {
    // get the console in raw mode
    tcgetattr(kfd, &cooked);
    struct termios raw;
    memcpy(&raw, &cooked, sizeof(struct termios));
    raw.c_lflag &= ~(ICANON | ECHO);
    // Setting a new line, then end of file
    raw.c_cc[VEOL] = 1;
    raw.c_cc[VEOF] = 2;
    tcsetattr(kfd, TCSANOW, &raw);
  }
  void readOne(char* c)
  {
    int rc = read(kfd, c, 1);
    if (rc < 0)
    {
      throw std::runtime_error("read failed");
    }
  }
  void shutdown()
  {
    tcsetattr(kfd, TCSANOW, &cooked);
  }

private:
  int kfd;
  struct termios cooked;
};

// Converts key-presses to Twist or Jog commands for Servo, in lieu of a controller
class DualArmKeyboardServo
{
public:
  DualArmKeyboardServo();
  int keyLoop();

private:
  void spin();
  void publishTwistCommand(const geometry_msgs::msg::TwistStamped& msg, ControlMode mode);
  void publishJointCommand(const control_msgs::msg::JointJog& msg, ControlMode mode);
  void printControlModeInfo();
  std::vector<std::string> getRightArmJointNames() const;
  std::vector<std::string> getLeftArmJointNames() const;

  rclcpp::Node::SharedPtr nh_;

  // Publishers for right arm
  rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr right_twist_pub_;
  rclcpp::Publisher<control_msgs::msg::JointJog>::SharedPtr right_joint_pub_;

  // Publishers for left arm
  rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr left_twist_pub_;
  rclcpp::Publisher<control_msgs::msg::JointJog>::SharedPtr left_joint_pub_;

  std::string frame_to_publish_;
  double joint_vel_cmd_;
  ControlMode current_control_mode_;
};

DualArmKeyboardServo::DualArmKeyboardServo() 
  : frame_to_publish_(BASE_FRAME_ID), 
    joint_vel_cmd_(1.0),
    current_control_mode_(ControlMode::RIGHT_ARM_ONLY)
{
  nh_ = rclcpp::Node::make_shared("dual_arm_keyboard_servo");

  // Create publishers for right arm
  right_twist_pub_ = nh_->create_publisher<geometry_msgs::msg::TwistStamped>(
      "/right_group/right_servo_node/delta_twist_cmds", ROS_QUEUE_SIZE);
  right_joint_pub_ = nh_->create_publisher<control_msgs::msg::JointJog>(
      "/right_group/right_servo_node/delta_joint_cmds", ROS_QUEUE_SIZE);

  // Create publishers for left arm
  left_twist_pub_ = nh_->create_publisher<geometry_msgs::msg::TwistStamped>(
      "/left_group/left_servo_node/delta_twist_cmds", ROS_QUEUE_SIZE);
  left_joint_pub_ = nh_->create_publisher<control_msgs::msg::JointJog>(
      "/left_group/left_servo_node/delta_joint_cmds", ROS_QUEUE_SIZE);
}

std::vector<std::string> DualArmKeyboardServo::getRightArmJointNames() const
{
  return {"right_joint_1", "right_joint_2", "right_joint_3", 
          "right_joint_4", "right_joint_5", "right_joint_6"};
}

std::vector<std::string> DualArmKeyboardServo::getLeftArmJointNames() const
{
  return {"left_joint_1", "left_joint_2", "left_joint_3", 
          "left_joint_4", "left_joint_5", "left_joint_6"};
}

void DualArmKeyboardServo::publishTwistCommand(const geometry_msgs::msg::TwistStamped& msg, ControlMode mode)
{
  auto right_msg = std::make_unique<geometry_msgs::msg::TwistStamped>(msg);
  auto left_msg = std::make_unique<geometry_msgs::msg::TwistStamped>(msg);

  switch (mode)
  {
    case ControlMode::RIGHT_ARM_ONLY:
      right_twist_pub_->publish(std::move(right_msg));
      break;
    case ControlMode::LEFT_ARM_ONLY:
      left_twist_pub_->publish(std::move(left_msg));
      break;
    case ControlMode::DUAL_ARM_SYNC:
      right_twist_pub_->publish(std::move(right_msg));
      left_twist_pub_->publish(std::move(left_msg));
      break;
    case ControlMode::DUAL_ARM_MIRROR:
      // Mirror the y-axis movement for left arm
      left_msg->twist.linear.y *= -1.0;
      left_msg->twist.angular.z *= -1.0;
      right_twist_pub_->publish(std::move(right_msg));
      left_twist_pub_->publish(std::move(left_msg));
      break;
  }
}

void DualArmKeyboardServo::publishJointCommand(const control_msgs::msg::JointJog& msg, ControlMode mode)
{
  switch (mode)
  {
    case ControlMode::RIGHT_ARM_ONLY:
      {
        auto right_msg = std::make_unique<control_msgs::msg::JointJog>(msg);
        right_joint_pub_->publish(std::move(right_msg));
      }
      break;
    case ControlMode::LEFT_ARM_ONLY:
      {
        auto left_msg = std::make_unique<control_msgs::msg::JointJog>(msg);
        // Convert joint names to left arm
        for (auto& joint_name : left_msg->joint_names)
        {
          if (joint_name.find("right_joint") != std::string::npos)
          {
            joint_name = std::regex_replace(joint_name, std::regex("right_joint"), "left_joint");
          }
        }
        left_joint_pub_->publish(std::move(left_msg));
      }
      break;
    case ControlMode::DUAL_ARM_SYNC:
      {
        auto right_msg = std::make_unique<control_msgs::msg::JointJog>(msg);
        auto left_msg = std::make_unique<control_msgs::msg::JointJog>(msg);
        
        // Convert joint names to left arm for left message
        for (auto& joint_name : left_msg->joint_names)
        {
          if (joint_name.find("right_joint") != std::string::npos)
          {
            joint_name = std::regex_replace(joint_name, std::regex("right_joint"), "left_joint");
          }
        }
        
        right_joint_pub_->publish(std::move(right_msg));
        left_joint_pub_->publish(std::move(left_msg));
      }
      break;
    case ControlMode::DUAL_ARM_MIRROR:
      {
        auto right_msg = std::make_unique<control_msgs::msg::JointJog>(msg);
        auto left_msg = std::make_unique<control_msgs::msg::JointJog>(msg);
        
        // Convert joint names and mirror some velocities for left arm
        for (auto& joint_name : left_msg->joint_names)
        {
          if (joint_name.find("right_joint") != std::string::npos)
          {
            joint_name = std::regex_replace(joint_name, std::regex("right_joint"), "left_joint");
          }
        }
        
        // Mirror certain joint movements (typically shoulder joints)
        for (size_t i = 0; i < left_msg->velocities.size(); ++i)
        {
          // Mirror joint 1 and 3 movements for symmetric motion
          if (i == 0 || i == 2)  // Joint 1 and 3
          {
            left_msg->velocities[i] *= -1.0;
          }
        }
        
        right_joint_pub_->publish(std::move(right_msg));
        left_joint_pub_->publish(std::move(left_msg));
      }
      break;
  }
}

void DualArmKeyboardServo::printControlModeInfo()
{
  const char* mode_str;
  switch (current_control_mode_)
  {
    case ControlMode::RIGHT_ARM_ONLY:
      mode_str = "RIGHT ARM ONLY";
      break;
    case ControlMode::LEFT_ARM_ONLY:
      mode_str = "LEFT ARM ONLY";
      break;
    case ControlMode::DUAL_ARM_SYNC:
      mode_str = "DUAL ARM SYNCHRONIZED";
      break;
    case ControlMode::DUAL_ARM_MIRROR:
      mode_str = "DUAL ARM MIRRORED";
      break;
  }
  
  printf("\n=== CURRENT CONTROL MODE: %s ===\n", mode_str);
  printf("Frame: %s\n", frame_to_publish_.c_str());
  printf("Joint velocity: %.1f\n", joint_vel_cmd_);
}

KeyboardReader input;

void quit(int sig)
{
  (void)sig;
  input.shutdown();
  rclcpp::shutdown();
  exit(0);
}

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  DualArmKeyboardServo keyboard_servo;

  signal(SIGINT, quit);

  int rc = keyboard_servo.keyLoop();
  input.shutdown();
  rclcpp::shutdown();

  return rc;
}

void DualArmKeyboardServo::spin()
{
  while (rclcpp::ok())
  {
    rclcpp::spin_some(nh_);
  }
}

int DualArmKeyboardServo::keyLoop()
{
  char c;
  bool publish_twist = false;
  bool publish_joint = false;

  std::thread{ std::bind(&DualArmKeyboardServo::spin, this) }.detach();

  puts("=== DUAL ARM ROBOT KEYBOARD CONTROL ===");
  puts("Reading from keyboard");
  puts("---------------------------");
  puts("CONTROL MODES:");
  puts("  'S' - Switch control mode (Right/Left/Dual-Sync/Dual-Mirror)");
  puts("  'T' - Quick toggle between Right and Left arm");
  puts("");
  puts("CARTESIAN CONTROL:");
  puts("  Arrow keys - Move in X/Y plane");
  puts("  '.' and ';' keys - Move in Z axis");
  puts("  7|8|9 - Rotate around X|Y|Z axes");
  puts("");
  puts("JOINT CONTROL:");
  puts("  1|2|3|4|5|6 - Control individual joints");
  puts("  'R' - Reverse joint movement direction");
  puts("");
  puts("FRAME CONTROL:");
  puts("  'W' - Use world frame (base_link)");
  puts("  'E' - Use end-effector frame");
  puts("");
  puts("'Q' to quit.");
  puts("---------------------------");
  
  printControlModeInfo();

  for (;;)
  {
    // get the next event from the keyboard
    try
    {
      input.readOne(&c);
    }
    catch (const std::runtime_error&)
    {
      perror("read():");
      return -1;
    }

    RCLCPP_DEBUG(nh_->get_logger(), "value: 0x%02X\n", c);

    // Create the messages we might publish
    auto twist_msg = std::make_unique<geometry_msgs::msg::TwistStamped>();
    auto joint_msg = std::make_unique<control_msgs::msg::JointJog>();

    // Use read key-press
    switch (c)
    {
      case KEYCODE_LEFT:
        RCLCPP_DEBUG(nh_->get_logger(), "LEFT");
        twist_msg->twist.linear.y = -1.0;
        publish_twist = true;
        break;
      case KEYCODE_RIGHT:
        RCLCPP_DEBUG(nh_->get_logger(), "RIGHT");
        twist_msg->twist.linear.y = 1.0;
        publish_twist = true;
        break;
      case KEYCODE_UP:
        RCLCPP_DEBUG(nh_->get_logger(), "UP");
        twist_msg->twist.linear.x = 1.0;
        publish_twist = true;
        break;
      case KEYCODE_DOWN:
        RCLCPP_DEBUG(nh_->get_logger(), "DOWN");
        twist_msg->twist.linear.x = -1.0;
        publish_twist = true;
        break;
      case KEYCODE_PERIOD:
        RCLCPP_DEBUG(nh_->get_logger(), "PERIOD");
        twist_msg->twist.linear.z = -1.0;
        publish_twist = true;
        break;
      case KEYCODE_SEMICOLON:
        RCLCPP_DEBUG(nh_->get_logger(), "SEMICOLON");
        twist_msg->twist.linear.z = 1.0;
        publish_twist = true;
        break;
      case KEYCODE_7:
        RCLCPP_DEBUG(nh_->get_logger(), "7 - Rotate X");
        twist_msg->twist.angular.x = joint_vel_cmd_;
        publish_twist = true;
        break;
      case KEYCODE_8:
        RCLCPP_DEBUG(nh_->get_logger(), "8 - Rotate Y");
        twist_msg->twist.angular.y = joint_vel_cmd_;
        publish_twist = true;
        break;
      case KEYCODE_9:
        RCLCPP_DEBUG(nh_->get_logger(), "9 - Rotate Z");
        twist_msg->twist.angular.z = joint_vel_cmd_;
        publish_twist = true;
        break;
      case KEYCODE_E:
        RCLCPP_DEBUG(nh_->get_logger(), "E - End-effector frame");
        switch (current_control_mode_)
        {
          case ControlMode::RIGHT_ARM_ONLY:
            frame_to_publish_ = RIGHT_EEF_FRAME_ID;
            break;
          case ControlMode::LEFT_ARM_ONLY:
            frame_to_publish_ = LEFT_EEF_FRAME_ID;
            break;
          default:
            frame_to_publish_ = BASE_FRAME_ID; // Use base frame for dual arm
            printf("Note: Using base frame for dual arm control\n");
            break;
        }
        printControlModeInfo();
        break;
      case KEYCODE_W:
        RCLCPP_DEBUG(nh_->get_logger(), "W - World frame");
        frame_to_publish_ = BASE_FRAME_ID;
        printControlModeInfo();
        break;
      case KEYCODE_1:
        RCLCPP_DEBUG(nh_->get_logger(), "1 - Joint 1");
        joint_msg->joint_names.push_back("right_joint_1");
        joint_msg->velocities.push_back(joint_vel_cmd_);
        publish_joint = true;
        break;
      case KEYCODE_2:
        RCLCPP_DEBUG(nh_->get_logger(), "2 - Joint 2");
        joint_msg->joint_names.push_back("right_joint_2");
        joint_msg->velocities.push_back(joint_vel_cmd_);
        publish_joint = true;
        break;
      case KEYCODE_3:
        RCLCPP_DEBUG(nh_->get_logger(), "3 - Joint 3");
        joint_msg->joint_names.push_back("right_joint_3");
        joint_msg->velocities.push_back(joint_vel_cmd_);
        publish_joint = true;
        break;
      case KEYCODE_4:
        RCLCPP_DEBUG(nh_->get_logger(), "4 - Joint 4");
        joint_msg->joint_names.push_back("right_joint_4");
        joint_msg->velocities.push_back(joint_vel_cmd_);
        publish_joint = true;
        break;
      case KEYCODE_5:
        RCLCPP_DEBUG(nh_->get_logger(), "5 - Joint 5");
        joint_msg->joint_names.push_back("right_joint_5");
        joint_msg->velocities.push_back(joint_vel_cmd_);
        publish_joint = true;
        break;
      case KEYCODE_6:
        RCLCPP_DEBUG(nh_->get_logger(), "6 - Joint 6");
        joint_msg->joint_names.push_back("right_joint_6");
        joint_msg->velocities.push_back(joint_vel_cmd_);
        publish_joint = true;
        break;
      case KEYCODE_R:
        RCLCPP_DEBUG(nh_->get_logger(), "R - Reverse direction");
        joint_vel_cmd_ *= -1;
        printControlModeInfo();
        break;
      case KEYCODE_T:
        RCLCPP_DEBUG(nh_->get_logger(), "T - Toggle arm");
        if (current_control_mode_ == ControlMode::RIGHT_ARM_ONLY)
        {
          current_control_mode_ = ControlMode::LEFT_ARM_ONLY;
        }
        else if (current_control_mode_ == ControlMode::LEFT_ARM_ONLY)
        {
          current_control_mode_ = ControlMode::RIGHT_ARM_ONLY;
        }
        printControlModeInfo();
        break;
      case KEYCODE_S:
        RCLCPP_DEBUG(nh_->get_logger(), "S - Switch control mode");
        switch (current_control_mode_)
        {
          case ControlMode::RIGHT_ARM_ONLY:
            current_control_mode_ = ControlMode::LEFT_ARM_ONLY;
            break;
          case ControlMode::LEFT_ARM_ONLY:
            current_control_mode_ = ControlMode::DUAL_ARM_SYNC;
            break;
          case ControlMode::DUAL_ARM_SYNC:
            current_control_mode_ = ControlMode::DUAL_ARM_MIRROR;
            break;
          case ControlMode::DUAL_ARM_MIRROR:
            current_control_mode_ = ControlMode::RIGHT_ARM_ONLY;
            break;
        }
        printControlModeInfo();
        break;
      case KEYCODE_Q:
        RCLCPP_DEBUG(nh_->get_logger(), "quit");
        return 0;
    }

    // If a key requiring a publish was pressed, publish the message now
    if (publish_twist)
    {
      twist_msg->header.stamp = nh_->now();
      twist_msg->header.frame_id = frame_to_publish_;
      publishTwistCommand(*twist_msg, current_control_mode_);
      publish_twist = false;
    }
    else if (publish_joint)
    {
      joint_msg->header.stamp = nh_->now();
      joint_msg->header.frame_id = BASE_FRAME_ID;
      publishJointCommand(*joint_msg, current_control_mode_);
      publish_joint = false;
    }
  }

  return 0;
} 