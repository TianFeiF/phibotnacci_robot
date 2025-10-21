#include <rclcpp/rclcpp.hpp>
#include <rviz_common/panel.hpp>
#include <rviz_common/config.hpp>
#include <controller_manager_msgs/srv/switch_controller.hpp>
#include <controller_manager_msgs/srv/list_controllers.hpp>

#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QGroupBox>
#include <QMessageBox>
#include <QApplication>
#include <QFont>

namespace dual_arm_controller_switch
{

class ControllerSwitchPanel : public rviz_common::Panel
{
Q_OBJECT

public:
  ControllerSwitchPanel(QWidget* parent = nullptr);
  virtual ~ControllerSwitchPanel() = default;

  void onInitialize() override;
  void load(const rviz_common::Config& config) override;
  void save(rviz_common::Config config) const override;

private slots:
  void switchToServoMode();
  void switchToDualArmMode();
  void updateStatus();

private:
  void setupUI();
  void updateControllerStatus();
  bool switchControllers(const std::vector<std::string>& activate, 
                        const std::vector<std::string>& deactivate);
  std::vector<std::string> getActiveControllers();

  // ROS2 clients
  rclcpp::Node::SharedPtr node_;
  rclcpp::Client<controller_manager_msgs::srv::SwitchController>::SharedPtr switch_client_;
  rclcpp::Client<controller_manager_msgs::srv::ListControllers>::SharedPtr list_client_;

  // UI elements
  QPushButton* servo_button_;
  QPushButton* dual_arm_button_;
  QLabel* status_label_;
  QLabel* mode_label_;
  QTimer* status_timer_;

  // Controller names
  std::vector<std::string> servo_controllers_;
  std::vector<std::string> dual_arm_controllers_;
  
  enum class ControlMode {
    UNKNOWN,
    SERVO,
    DUAL_ARM
  };
  
  ControlMode current_mode_;
};

ControllerSwitchPanel::ControllerSwitchPanel(QWidget* parent)
  : rviz_common::Panel(parent)
  , current_mode_(ControlMode::UNKNOWN)
{
  // Initialize controller names
  servo_controllers_ = {"left_arm_controller", "right_arm_controller"};
  dual_arm_controllers_ = {"dual_arm_controller"};
  
  setupUI();
}

void ControllerSwitchPanel::onInitialize()
{
  // Initialize ROS2 node and clients
  node_ = std::make_shared<rclcpp::Node>("controller_switch_panel");
  
  switch_client_ = node_->create_client<controller_manager_msgs::srv::SwitchController>(
    "/controller_manager/switch_controller");
  list_client_ = node_->create_client<controller_manager_msgs::srv::ListControllers>(
    "/controller_manager/list_controllers");
  
  // Start status update timer
  status_timer_->start(2000); // Update every 2 seconds
  
  // Initial status update
  updateStatus();
}

void ControllerSwitchPanel::setupUI()
{
  QVBoxLayout* layout = new QVBoxLayout();
  
  // Title
  QLabel* title = new QLabel("双臂控制器切换");
  QFont title_font = title->font();
  title_font.setBold(true);
  title_font.setPointSize(12);
  title->setFont(title_font);
  title->setAlignment(Qt::AlignCenter);
  layout->addWidget(title);
  
  // Current mode display
  QGroupBox* status_group = new QGroupBox("当前状态");
  QVBoxLayout* status_layout = new QVBoxLayout();
  
  mode_label_ = new QLabel("模式: 检测中...");
  mode_label_->setStyleSheet("QLabel { font-weight: bold; color: blue; }");
  status_layout->addWidget(mode_label_);
  
  status_label_ = new QLabel("状态: 正在检测控制器...");
  status_layout->addWidget(status_label_);
  
  status_group->setLayout(status_layout);
  layout->addWidget(status_group);
  
  // Control buttons
  QGroupBox* button_group = new QGroupBox("控制器切换");
  QVBoxLayout* button_layout = new QVBoxLayout();
  
  // Servo mode button
  servo_button_ = new QPushButton("🎮 切换到Servo控制模式");
  servo_button_->setStyleSheet(
    "QPushButton {"
    "  background-color: #4CAF50;"
    "  border: none;"
    "  color: white;"
    "  padding: 10px;"
    "  text-align: center;"
    "  font-size: 14px;"
    "  margin: 2px;"
    "  border-radius: 5px;"
    "}"
    "QPushButton:hover {"
    "  background-color: #45a049;"
    "}"
    "QPushButton:pressed {"
    "  background-color: #3d8b40;"
    "}"
  );
  connect(servo_button_, &QPushButton::clicked, this, &ControllerSwitchPanel::switchToServoMode);
  button_layout->addWidget(servo_button_);
  
  // Dual arm mode button
  dual_arm_button_ = new QPushButton("🤝 切换到双臂MoveIt模式");
  dual_arm_button_->setStyleSheet(
    "QPushButton {"
    "  background-color: #2196F3;"
    "  border: none;"
    "  color: white;"
    "  padding: 10px;"
    "  text-align: center;"
    "  font-size: 14px;"
    "  margin: 2px;"
    "  border-radius: 5px;"
    "}"
    "QPushButton:hover {"
    "  background-color: #1976D2;"
    "}"
    "QPushButton:pressed {"
    "  background-color: #1565C0;"
    "}"
  );
  connect(dual_arm_button_, &QPushButton::clicked, this, &ControllerSwitchPanel::switchToDualArmMode);
  button_layout->addWidget(dual_arm_button_);
  
  button_group->setLayout(button_layout);
  layout->addWidget(button_group);
  
  // Information
  QLabel* info = new QLabel(
    "💡 提示:\n"
    "• Servo模式: 支持键盘控制和单臂MoveIt规划\n"
    "• 双臂模式: 支持plan_group双臂协调控制"
  );
  info->setStyleSheet("QLabel { color: gray; font-size: 10px; }");
  info->setWordWrap(true);
  layout->addWidget(info);
  
  layout->addStretch();
  setLayout(layout);
  
  // Initialize timer
  status_timer_ = new QTimer(this);
  connect(status_timer_, &QTimer::timeout, this, &ControllerSwitchPanel::updateStatus);
}

void ControllerSwitchPanel::switchToServoMode()
{
  servo_button_->setEnabled(false);
  servo_button_->setText("切换中...");
  
  if (switchControllers(servo_controllers_, dual_arm_controllers_))
  {
    QMessageBox::information(this, "成功", "✅ 已切换到Servo控制模式\n现在可以使用键盘控制或单臂MoveIt规划");
    current_mode_ = ControlMode::SERVO;
  }
  else
  {
    QMessageBox::warning(this, "失败", "❌ 切换到Servo控制模式失败\n请检查控制器管理器状态");
  }
  
  servo_button_->setEnabled(true);
  servo_button_->setText("🎮 切换到Servo控制模式");
  updateStatus();
}

void ControllerSwitchPanel::switchToDualArmMode()
{
  dual_arm_button_->setEnabled(false);
  dual_arm_button_->setText("切换中...");
  
  if (switchControllers(dual_arm_controllers_, servo_controllers_))
  {
    QMessageBox::information(this, "成功", "✅ 已切换到双臂MoveIt模式\n现在可以使用plan_group进行双臂协调规划");
    current_mode_ = ControlMode::DUAL_ARM;
  }
  else
  {
    QMessageBox::warning(this, "失败", "❌ 切换到双臂MoveIt模式失败\n请检查控制器管理器状态");
  }
  
  dual_arm_button_->setEnabled(true);
  dual_arm_button_->setText("🤝 切换到双臂MoveIt模式");
  updateStatus();
}

bool ControllerSwitchPanel::switchControllers(const std::vector<std::string>& activate, 
                                             const std::vector<std::string>& deactivate)
{
  if (!switch_client_->wait_for_service(std::chrono::seconds(2)))
  {
    return false;
  }
  
  auto request = std::make_shared<controller_manager_msgs::srv::SwitchController::Request>();
  request->activate_controllers = activate;
  request->deactivate_controllers = deactivate;
  request->strictness = controller_manager_msgs::srv::SwitchController::Request::STRICT;
  request->activate_asap = true;
  
  auto future = switch_client_->async_send_request(request);
  
  // Wait for response with timeout
  if (rclcpp::spin_until_future_complete(node_, future, std::chrono::seconds(5)) 
      == rclcpp::FutureReturnCode::SUCCESS)
  {
    return future.get()->ok;
  }
  
  return false;
}

std::vector<std::string> ControllerSwitchPanel::getActiveControllers()
{
  std::vector<std::string> active_controllers;
  
  if (!list_client_->wait_for_service(std::chrono::seconds(1)))
  {
    return active_controllers;
  }
  
  auto request = std::make_shared<controller_manager_msgs::srv::ListControllers::Request>();
  auto future = list_client_->async_send_request(request);
  
  if (rclcpp::spin_until_future_complete(node_, future, std::chrono::seconds(2)) 
      == rclcpp::FutureReturnCode::SUCCESS)
  {
    auto response = future.get();
    for (const auto& controller : response->controller)
    {
      if (controller.state == "active")
      {
        active_controllers.push_back(controller.name);
      }
    }
  }
  
  return active_controllers;
}

void ControllerSwitchPanel::updateStatus()
{
  if (!node_)
    return;
  
  auto active_controllers = getActiveControllers();
  
  // Check which mode is active
  bool servo_active = std::all_of(servo_controllers_.begin(), servo_controllers_.end(),
    [&active_controllers](const std::string& ctrl) {
      return std::find(active_controllers.begin(), active_controllers.end(), ctrl) 
             != active_controllers.end();
    });
  
  bool dual_active = std::all_of(dual_arm_controllers_.begin(), dual_arm_controllers_.end(),
    [&active_controllers](const std::string& ctrl) {
      return std::find(active_controllers.begin(), active_controllers.end(), ctrl) 
             != active_controllers.end();
    });
  
  if (servo_active && !dual_active)
  {
    current_mode_ = ControlMode::SERVO;
    mode_label_->setText("模式: 🎮 Servo控制模式");
    mode_label_->setStyleSheet("QLabel { font-weight: bold; color: green; }");
    status_label_->setText("状态: ✅ 左臂控制器激活, 右臂控制器激活");
    
    servo_button_->setEnabled(false);
    dual_arm_button_->setEnabled(true);
  }
  else if (dual_active && !servo_active)
  {
    current_mode_ = ControlMode::DUAL_ARM;
    mode_label_->setText("模式: 🤝 双臂MoveIt模式");
    mode_label_->setStyleSheet("QLabel { font-weight: bold; color: blue; }");
    status_label_->setText("状态: ✅ 双臂控制器激活");
    
    servo_button_->setEnabled(true);
    dual_arm_button_->setEnabled(false);
  }
  else
  {
    current_mode_ = ControlMode::UNKNOWN;
    mode_label_->setText("模式: ⚠️ 未知状态");
    mode_label_->setStyleSheet("QLabel { font-weight: bold; color: red; }");
    status_label_->setText("状态: ❌ 控制器状态异常");
    
    servo_button_->setEnabled(true);
    dual_arm_button_->setEnabled(true);
  }
}

void ControllerSwitchPanel::load(const rviz_common::Config& config)
{
  rviz_common::Panel::load(config);
}

void ControllerSwitchPanel::save(rviz_common::Config config) const
{
  rviz_common::Panel::save(config);
}

} // namespace dual_arm_controller_switch

#include <pluginlib/class_list_macros.hpp>
PLUGINLIB_EXPORT_CLASS(dual_arm_controller_switch::ControllerSwitchPanel, rviz_common::Panel)

#include "controller_switch_panel.moc" 