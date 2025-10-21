#include "../include/monitor_widget.h"
#include "../include/network_monitor.h"
#include <QtWidgets/QMessageBox>
#include <QtCore/QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSerialPort>
#include "modbus_util.h"

MonitorWidget::MonitorWidget(QWidget *parent)
    : QWidget(parent)
    , rclcpp::Node("monitor_widget")
    , m_networkMonitor(nullptr)
    , m_statusTimer(nullptr)
    , m_autoConnectTimer(nullptr)
    , m_rosSpinTimer(nullptr)
    , m_alarmTimer(nullptr)
    , m_flashTimer(nullptr)
    , m_serialPort(nullptr)
    , m_defaultIp("192.168.10.122")
    , m_defaultPort(8080)
    , m_autoConnectEnabled(true)
    , m_batteryThreshold(20)
    , m_currentBatteryLevel(100)
    , m_isAlarming(false)
    , m_isFlashing(false)
{
    setupUI();
    setupConnections();
    
    // Initialize network monitor
    m_networkMonitor = new NetworkMonitor(this);
    
    // Setup status timer
    m_statusTimer = new QTimer(this);
    m_statusTimer->setInterval(1000); // Update every second
    connect(m_statusTimer, &QTimer::timeout, this, &MonitorWidget::updateConnectionStatus);
    m_statusTimer->start();
    
    // Setup auto-connect timer
    m_autoConnectTimer = new QTimer(this);
    m_autoConnectTimer->setSingleShot(true);
    m_autoConnectTimer->setInterval(2000); // Auto-connect after 2 seconds
    connect(m_autoConnectTimer, &QTimer::timeout, this, &MonitorWidget::autoConnect);
    
    // Setup ROS2 spin timer
    m_rosSpinTimer = new QTimer(this);
    m_rosSpinTimer->setInterval(10); // Spin every 10ms
    connect(m_rosSpinTimer, &QTimer::timeout, [this]() {
        if (rclcpp::ok()) {
            rclcpp::spin_some(this->get_node_base_interface());
        }
    });
    m_rosSpinTimer->start();
    
    // Setup battery alarm timer (check every 3 seconds)
    m_alarmTimer = new QTimer(this);
    m_alarmTimer->setInterval(3000);
    connect(m_alarmTimer, &QTimer::timeout, this, &MonitorWidget::onBatteryAlarm);
    m_alarmTimer->start();
    
    // Setup flash timer (500ms flash duration)
    m_flashTimer = new QTimer(this);
    m_flashTimer->setInterval(500);
    m_flashTimer->setSingleShot(true);
    connect(m_flashTimer, &QTimer::timeout, this, &MonitorWidget::stopFlashingLight);
    
    // Store original style sheet
    m_originalStyleSheet = this->styleSheet();
    
    // Setup ROS2 subscribers
    m_motorStateSubscriber = this->create_subscription<sensor_msgs::msg::JointState>(
        "/motor_control/motor_state", 10,
        std::bind(&MonitorWidget::motorStateCallback, this, std::placeholders::_1));
    
    m_operateModeStateSubscriber = this->create_subscription<eu_motor_control::msg::OperateMode>(
        "/motor_control/operate_mode_state", 10,
        std::bind(&MonitorWidget::operateModeStateCallback, this, std::placeholders::_1));
    
    // Connect network monitor signals
    connect(m_networkMonitor, &NetworkMonitor::connectionStatusChanged,
            this, &MonitorWidget::onConnectionStatusChanged);
    connect(m_networkMonitor, &NetworkMonitor::dataReceived,
            this, &MonitorWidget::onDataReceived);
    connect(m_networkMonitor, &NetworkMonitor::errorOccurred,
            this, &MonitorWidget::onError);
    
    addLogMessage("监控系统已启动", "INFO");
    addLogMessage(QString("默认目标: %1:%2").arg(m_defaultIp).arg(m_defaultPort), "INFO");
    addLogMessage("ROS2订阅已启动: /motor_control/motor_state", "INFO");
    addLogMessage("ROS2订阅已启动: /motor_control/operate_mode_state", "INFO");
    addLogMessage("2秒后自动连接...", "INFO");
    
    // Initialize serial port
    if (initializeSerialPort()) {
        addLogMessage("串口初始化成功", "SUCCESS");
    } else {
        addLogMessage("串口初始化失败", "ERROR");
    }
    
    // Start auto-connect timer
    m_autoConnectTimer->start();
}

MonitorWidget::~MonitorWidget()
{
    if (m_networkMonitor && m_networkMonitor->isConnected()) {
        m_networkMonitor->disconnectFromHost();
    }
    
    // Close serial port
    closeSerialPort();
}

void MonitorWidget::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    
    // Connection Group
    m_connectionGroup = new QGroupBox("连接设置", this);
    m_connectionLayout = new QGridLayout(m_connectionGroup);
    
    m_connectionLayout->addWidget(new QLabel("IP地址:"), 0, 0);
    m_ipEdit = new QLineEdit(m_defaultIp, this);
    m_connectionLayout->addWidget(m_ipEdit, 0, 1);
    
    m_connectionLayout->addWidget(new QLabel("端口:"), 0, 2);
    m_portEdit = new QLineEdit(QString::number(m_defaultPort), this);
    m_portEdit->setMaximumWidth(100);
    m_connectionLayout->addWidget(m_portEdit, 0, 3);
    
    m_connectBtn = new QPushButton("连接", this);
    m_connectBtn->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; padding: 5px; border-radius: 3px; }");
    m_connectionLayout->addWidget(m_connectBtn, 0, 4);
    
    m_disconnectBtn = new QPushButton("断开", this);
    m_disconnectBtn->setStyleSheet("QPushButton { background-color: #f44336; color: white; padding: 5px; border-radius: 3px; }");
    m_disconnectBtn->setEnabled(false);
    m_connectionLayout->addWidget(m_disconnectBtn, 0, 5);
    
    m_connectionLayout->addWidget(new QLabel("状态:"), 1, 0);
    m_statusLabel = new QLabel("未连接 (自动连接中...)", this);
    m_statusLabel->setStyleSheet("QLabel { color: orange; font-weight: bold; }");
    m_connectionLayout->addWidget(m_statusLabel, 1, 1, 1, 3);
    
    m_mainLayout->addWidget(m_connectionGroup);
    
    // Control Group
    m_controlGroup = new QGroupBox("控制命令", this);
    m_controlLayout = new QHBoxLayout(m_controlGroup);
    
    m_controlLayout->addWidget(new QLabel("命令:"));
    m_commandEdit = new QLineEdit(this);
    m_commandEdit->setPlaceholderText("输入要发送的命令或数据...");
    m_controlLayout->addWidget(m_commandEdit);
    
    m_sendBtn = new QPushButton("发送", this);
    m_sendBtn->setStyleSheet("QPushButton { background-color: #2196F3; color: white; padding: 5px; border-radius: 3px; }");
    m_sendBtn->setEnabled(false);
    m_controlLayout->addWidget(m_sendBtn);
    
    m_clearBtn = new QPushButton("清空日志", this);
    m_clearBtn->setStyleSheet("QPushButton { background-color: #FF9800; color: white; padding: 5px; border-radius: 3px; }");
    m_controlLayout->addWidget(m_clearBtn);
    
    m_mainLayout->addWidget(m_controlGroup);
    
    // Main Content Area with Tabs
    m_tabWidget = new QTabWidget(this);
    
    // Status Monitoring Tab
    setupStatusTable();
    
    // Battery Monitoring Tab
    setupBatteryDisplay();
    
    // Motor Monitoring Tab
    setupMotorMonitoring();
    
    // Log Tab
    m_logTab = new QWidget();
    m_logTabLayout = new QVBoxLayout(m_logTab);
    
    m_logTextEdit = new QTextEdit(this);
    m_logTextEdit->setReadOnly(true);
    m_logTextEdit->setFont(QFont("Consolas", 9));
    m_logTextEdit->setStyleSheet("QTextEdit { background-color: #f5f5f5; border: 1px solid #ddd; }");
    m_logTabLayout->addWidget(m_logTextEdit);
    
    m_tabWidget->addTab(m_statusTab, "📊 GPIO状态监控");
    m_tabWidget->addTab(m_batteryTab, "🔋 电池监控");
    m_tabWidget->addTab(m_motorTab, "⚙️ 电机监控");
    m_tabWidget->addTab(m_logTab, "📋 日志");
    
    m_mainLayout->addWidget(m_tabWidget);
    
    setLayout(m_mainLayout);
}

void MonitorWidget::setupConnections()
{
    connect(m_connectBtn, &QPushButton::clicked, this, &MonitorWidget::connectToServer);
    connect(m_disconnectBtn, &QPushButton::clicked, this, &MonitorWidget::disconnectFromServer);
    connect(m_sendBtn, &QPushButton::clicked, this, &MonitorWidget::sendCommand);
    connect(m_clearBtn, &QPushButton::clicked, this, &MonitorWidget::clearLog);
    
    // Enter key in command edit
    connect(m_commandEdit, &QLineEdit::returnPressed, this, &MonitorWidget::sendCommand);
}

void MonitorWidget::connectToServer()
{
    QString ip = m_ipEdit->text().trimmed();
    int port = m_portEdit->text().toInt();
    
    if (ip.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入有效的IP地址");
        return;
    }
    
    if (port <= 0 || port > 65535) {
        QMessageBox::warning(this, "警告", "请输入有效的端口号 (1-65535)");
        return;
    }
    
    addLogMessage(QString("正在连接到 %1:%2...").arg(ip).arg(port), "INFO");
    
    m_connectBtn->setEnabled(false);
    m_connectBtn->setText("连接中...");
    
    // Try TCP connection first
    m_networkMonitor->connectToHost(ip, port, NetworkMonitor::TCP_CONNECTION);
}

void MonitorWidget::disconnectFromServer()
{
    addLogMessage("正在断开连接...", "INFO");
    m_networkMonitor->disconnectFromHost();
}

void MonitorWidget::sendCommand()
{
    if (!m_networkMonitor->isConnected()) {
        QMessageBox::warning(this, "警告", "请先建立连接");
        return;
    }
    
    QString command = m_commandEdit->text().trimmed();
    if (command.isEmpty()) {
        QMessageBox::information(this, "提示", "请输入要发送的命令");
        return;
    }
    
    addLogMessage(QString("发送: %1").arg(command), "SEND");
    m_networkMonitor->sendData(command);
    m_commandEdit->clear();
}

void MonitorWidget::clearLog()
{
    m_logTextEdit->clear();
    addLogMessage("日志已清空", "INFO");
}

void MonitorWidget::onConnectionStatusChanged(bool connected)
{
    if (connected) {
        m_statusLabel->setText("已连接");
        m_statusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
        
        m_connectBtn->setEnabled(false);
        m_disconnectBtn->setEnabled(true);
        m_sendBtn->setEnabled(true);
        
        addLogMessage(QString("连接成功: %1").arg(m_networkMonitor->getConnectionInfo()), "SUCCESS");
    } else {
        m_statusLabel->setText("未连接");
        m_statusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");
        
        m_connectBtn->setEnabled(true);
        m_connectBtn->setText("连接");
        m_disconnectBtn->setEnabled(false);
        m_sendBtn->setEnabled(false);
        
        addLogMessage("连接已断开", "INFO");
    }
}

void MonitorWidget::onDataReceived(const QString &data)
{
    addLogMessage(QString("接收: %1").arg(data), "RECV");
    
    // Parse and display structured data
    parseAndDisplayData(data);
}

void MonitorWidget::onError(const QString &error)
{
    addLogMessage(QString("错误: %1").arg(error), "ERROR");
    
    // Reset UI on error
    m_connectBtn->setEnabled(true);
    m_connectBtn->setText("连接");
    m_disconnectBtn->setEnabled(false);
    m_sendBtn->setEnabled(false);
}

void MonitorWidget::updateConnectionStatus()
{
    // This can be used for periodic status updates
    // Currently just keeping the connection alive
}

void MonitorWidget::setupStatusTable()
{
    m_statusTab = new QWidget();
    m_statusTabLayout = new QVBoxLayout(m_statusTab);
    
    // Create status table
    m_statusTable = new QTableWidget(7, 5, this);  // 7 rows for GPIO pins, 5 columns
    m_statusTable->setHorizontalHeaderLabels(QStringList() << "GPIO引脚" << "状态" << "电流(mA)" << "最后更新" << "操作");
    
    // Set up GPIO pins
    QStringList gpioPins = {"PB14(电机)", "PB15", "PC6", "PC7", "PC8", "PC9", "PA8"};
    for (int i = 0; i < gpioPins.size(); ++i) {
        m_statusTable->setItem(i, 0, new QTableWidgetItem(gpioPins[i]));
        m_statusTable->setItem(i, 1, new QTableWidgetItem("OFF"));
        m_statusTable->setItem(i, 2, new QTableWidgetItem("0"));
        m_statusTable->setItem(i, 3, new QTableWidgetItem("--:--:--"));
        // Set initial colors
        m_statusTable->item(i, 1)->setBackground(QColor(255, 200, 200));
        // 以太网切换按钮
        QPushButton* btn = new QPushButton("切换", m_statusTable);
        // Modbus切换按钮
        QPushButton* modbusBtn = new QPushButton("Modbus切换", m_statusTable);
        QWidget* btnWidget = new QWidget(m_statusTable);
        QHBoxLayout* btnLayout = new QHBoxLayout(btnWidget);
        btnLayout->setContentsMargins(0,0,0,0);
        btnLayout->addWidget(btn);
        btnLayout->addWidget(modbusBtn);
        btnWidget->setLayout(btnLayout);
        m_statusTable->setCellWidget(i, 4, btnWidget);
        // 以太网控制
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            int pin = i;
            int curState = (m_statusTable->item(i,1)->text() == "ON") ? 1 : 0;
            int newValue = curState ? 0 : 1;
            QJsonObject cmd;
            cmd["id"] = QDateTime::currentSecsSinceEpoch();
            cmd["command"] = "set_gpio";
            cmd["pin"] = pin;
            cmd["value"] = newValue;
            QJsonDocument doc(cmd);
            QString json_str = doc.toJson(QJsonDocument::Compact);
            m_networkMonitor->sendData(json_str);
            addLogMessage(QString("发送GPIO控制: pin=%1, value=%2").arg(pin).arg(newValue), "SEND");
        });
        // Modbus控制
        connect(modbusBtn, &QPushButton::clicked, this, [this, i]() {
            int pin = i;
            int curState = (m_statusTable->item(i,1)->text() == "ON") ? 1 : 0;
            bool newValue = curState ? false : true;
            
            // 使用新的sendModbusCommand方法
            if (sendModbusCommand(0x01, pin, newValue)) {
                addLogMessage(QString("GPIO %1 Modbus控制命令发送成功").arg(pin), "SUCCESS");
            } else {
                addLogMessage(QString("GPIO %1 Modbus控制命令发送失败").arg(pin), "ERROR");
            }
        });
    }


// MonitorWidget成员变量补充：
// QSerialPort* m_serialPort = nullptr;
    
    // Style the table
    m_statusTable->setAlternatingRowColors(true);
    m_statusTable->horizontalHeader()->setStretchLastSection(true);
    m_statusTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    
    m_statusTabLayout->addWidget(m_statusTable);
}

void MonitorWidget::setupBatteryDisplay()
{
    m_batteryTab = new QWidget();
    m_batteryTabLayout = new QVBoxLayout(m_batteryTab);
    
    // Main battery info layout
    m_batteryLayout = new QGridLayout();
    
    // Battery percentage progress bar
    m_batteryProgress = new QProgressBar(this);
    m_batteryProgress->setRange(0, 100);
    m_batteryProgress->setValue(0);
    m_batteryProgress->setStyleSheet(
        "QProgressBar { border: 2px solid grey; border-radius: 5px; text-align: center; }"
        "QProgressBar::chunk { background-color: #4CAF50; }"
    );
    m_batteryLayout->addWidget(new QLabel("电池电量:"), 0, 0);
    m_batteryLayout->addWidget(m_batteryProgress, 0, 1, 1, 2);
    
    // Voltage
    m_batteryLayout->addWidget(new QLabel("电压:"), 1, 0);
    m_voltageLabel = new QLabel("-- V", this);
    m_voltageLabel->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #2196F3; }");
    m_batteryLayout->addWidget(m_voltageLabel, 1, 1);
    
    // Current
    m_batteryLayout->addWidget(new QLabel("电流:"), 1, 2);
    m_currentLabel = new QLabel("-- A", this);
    m_currentLabel->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #FF9800; }");
    m_batteryLayout->addWidget(m_currentLabel, 1, 3);
    
    // RSOC
    m_batteryLayout->addWidget(new QLabel("电量百分比:"), 2, 0);
    m_rsocLabel = new QLabel("--%", this);
    m_rsocLabel->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #4CAF50; }");
    m_batteryLayout->addWidget(m_rsocLabel, 2, 1);
    
    // Remaining Capacity
    m_batteryLayout->addWidget(new QLabel("剩余容量:"), 2, 2);
    m_remCapLabel = new QLabel("-- mAh", this);
    m_batteryLayout->addWidget(m_remCapLabel, 2, 3);
    
    // Actual Capacity
    m_batteryLayout->addWidget(new QLabel("实际容量:"), 3, 0);
    m_actCapLabel = new QLabel("-- mAh", this);
    m_batteryLayout->addWidget(m_actCapLabel, 3, 1);
    
    // Cycle count
    m_batteryLayout->addWidget(new QLabel("循环次数:"), 3, 2);
    m_cycleLabel = new QLabel("--", this);
    m_batteryLayout->addWidget(m_cycleLabel, 3, 3);
    
    // Protection status
    m_batteryLayout->addWidget(new QLabel("保护状态:"), 4, 0);
    m_protLabel = new QLabel("0x0000", this);
    m_batteryLayout->addWidget(m_protLabel, 4, 1);
    
    // FET status
    m_batteryLayout->addWidget(new QLabel("FET状态:"), 4, 2);
    m_fetLabel = new QLabel("0x00", this);
    m_batteryLayout->addWidget(m_fetLabel, 4, 3);
    
    // Communication status
    m_batteryLayout->addWidget(new QLabel("通信状态:"), 5, 0);
    m_commLabel = new QLabel("--", this);
    m_batteryLayout->addWidget(m_commLabel, 5, 1);
    
    // Capacity progress bar
    m_capacityProgress = new QProgressBar(this);
    m_capacityProgress->setRange(0, 35000); // Assume max capacity around 35000mAh
    m_capacityProgress->setValue(0);
    m_capacityProgress->setFormat("%v mAh");
    m_batteryLayout->addWidget(new QLabel("容量显示:"), 6, 0);
    m_batteryLayout->addWidget(m_capacityProgress, 6, 1, 1, 3);
    
    m_batteryTabLayout->addLayout(m_batteryLayout);
    
    // Battery Alarm Settings
    m_alarmGroup = new QGroupBox("电量报警设置", this);
    m_alarmLayout = new QGridLayout(m_alarmGroup);
    
    m_alarmLayout->addWidget(new QLabel("报警阈值 (%):"), 0, 0);
    m_thresholdEdit = new QLineEdit(QString::number(m_batteryThreshold), this);
    m_thresholdEdit->setMaximumWidth(80);
    m_thresholdEdit->setValidator(new QIntValidator(1, 100, this));
    m_alarmLayout->addWidget(m_thresholdEdit, 0, 1);
    
    m_setThresholdBtn = new QPushButton("设置", this);
    m_setThresholdBtn->setStyleSheet("QPushButton { background-color: #2196F3; color: white; padding: 5px; border-radius: 3px; }");
    connect(m_setThresholdBtn, &QPushButton::clicked, this, &MonitorWidget::onBatteryThresholdChanged);
    m_alarmLayout->addWidget(m_setThresholdBtn, 0, 2);
    
    m_thresholdStatusLabel = new QLabel(QString("当前阈值: %1%").arg(m_batteryThreshold), this);
    m_thresholdStatusLabel->setStyleSheet("QLabel { color: #666; font-style: italic; }");
    m_alarmLayout->addWidget(m_thresholdStatusLabel, 1, 0, 1, 3);
    
    m_alarmLayout->addWidget(new QLabel("报警状态:"), 2, 0);
    m_alarmStatusLabel = new QLabel("正常", this);
    m_alarmStatusLabel->setStyleSheet("color: green;");
    m_alarmLayout->addWidget(m_alarmStatusLabel, 2, 1, 1, 2);
    
    QLabel *infoLabel = new QLabel("⚠️ 当电量低于阈值时，界面将每3秒闪红光500ms", this);
    infoLabel->setStyleSheet("QLabel { color: #FF9800; font-size: 11px; }");
    infoLabel->setWordWrap(true);
    m_alarmLayout->addWidget(infoLabel, 3, 0, 1, 3);
    
    m_batteryTabLayout->addWidget(m_alarmGroup);
    m_batteryTabLayout->addStretch();
}

void MonitorWidget::autoConnect()
{
    if (m_autoConnectEnabled && !m_networkMonitor->isConnected()) {
        addLogMessage("尝试自动连接...", "INFO");
        connectToServer();
    }
}

void MonitorWidget::parseAndDisplayData(const QString &data)
{
    // 新增：支持JSON格式心跳消息
    if (data.trimmed().startsWith('{')) {
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8(), &err);
        if (!doc.isNull() && doc.isObject()) {
            QJsonObject obj = doc.object();
            // 1. 处理outputs
            if (obj.contains("outputs")) {
                QJsonObject outputs = obj["outputs"].toObject();
                QStringList gpioPins = {"PB14", "PB15", "PC6", "PC7", "PC8", "PC9", "PA8"};
                QString currentTime = QDateTime::currentDateTime().toString("hh:mm:ss");
                for (int i = 0; i < gpioPins.size(); ++i) {
                    QString pin = gpioPins[i];
                    if (outputs.contains(pin)) {
                        QJsonObject pinObj = outputs[pin].toObject();
                        int state = pinObj["state"].toInt();
                        int current = pinObj["current"].toInt();
                        m_statusTable->item(i, 1)->setText(state ? "ON" : "OFF");
                        m_statusTable->item(i, 2)->setText(QString::number(current));
                        m_statusTable->item(i, 3)->setText(currentTime);
                        m_statusTable->item(i, 1)->setBackground(state ? QColor(200,255,200) : QColor(255,200,200));
                        // 电流颜色
                        if (current > 500) m_statusTable->item(i,2)->setBackground(QColor(255,100,100));
                        else if (current > 200) m_statusTable->item(i,2)->setBackground(QColor(255,200,100));
                        else if (current > 0) m_statusTable->item(i,2)->setBackground(QColor(255,255,200));
                        else m_statusTable->item(i,2)->setBackground(QColor(240,240,240));
                    }
                }
            }
            // 2. 处理battery
            if (obj.contains("battery")) {
                QJsonObject battery = obj["battery"].toObject();
                if (battery.contains("voltage")) m_voltageLabel->setText(QString::number(battery["voltage"].toDouble()) + " V");
                if (battery.contains("current")) m_currentLabel->setText(QString::number(battery["current"].toDouble()) + " A");
                if (battery.contains("rsoc")) {
                    int rsoc = battery["rsoc"].toInt();
                    m_rsocLabel->setText(QString::number(rsoc) + "%");
                    m_batteryProgress->setValue(rsoc);
                }
                if (battery.contains("remaining_capacity")) m_remCapLabel->setText(QString::number(battery["remaining_capacity"].toInt()) + " mAh");
                if (battery.contains("actual_capacity")) m_actCapLabel->setText(QString::number(battery["actual_capacity"].toInt()) + " mAh");
                if (battery.contains("cycle_count")) m_cycleLabel->setText(QString::number(battery["cycle_count"].toInt()));
                if (battery.contains("protection_status")) m_protLabel->setText(battery["protection_status"].toString());
                if (battery.contains("fet_control_status")) m_fetLabel->setText(battery["fet_control_status"].toString());
                if (battery.contains("communication")) m_commLabel->setText(battery["communication"].toString());
            }
            // 3. 处理set_gpio返回
            if (obj.contains("command") && obj["command"].toString() == "set_gpio") {
                int status = obj.value("status").toInt(-1);
                QJsonObject dataObj = obj.value("data").toObject();
                int pin = dataObj.value("pin").toInt(-1);
                int value = dataObj.value("value").toInt(-1);
                QString msg = QString("GPIO控制反馈: pin=%1, value=%2, status=%3").arg(pin).arg(value).arg(status);
                addLogMessage(msg, status==0 ? "SUCCESS" : "ERROR");
            }
            return;
        }
    }
    // 兼容老格式
    if (data.startsWith("Status:")) {
        updateStatusTable(data);
    } else if (data.startsWith("Battery:")) {
        updateBatteryInfo(data);
    }
}

void MonitorWidget::updateStatusTable(const QString &statusData)
{
    // Example: "Status: PB14=1(177mA) PB15=1(0mA) PC6=1(725mA) PC7=1(796mA) PC8=1(0mA) PC9=1(0mA) PA8=1(155mA)"
    QRegularExpression re("(\\w+)=(\\d+)\\((\\d+)mA\\)");
    QRegularExpressionMatchIterator it = re.globalMatch(statusData);
    
    QString currentTime = QDateTime::currentDateTime().toString("hh:mm:ss");
    
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        QString pin = match.captured(1);
        QString status = match.captured(2);
        QString current = match.captured(3);
        
        // Find the row for this pin
        for (int row = 0; row < m_statusTable->rowCount(); ++row) {
            if (m_statusTable->item(row, 0)->text() == pin) {
                // Update status
                m_statusTable->item(row, 1)->setText(status);
                
                // Update current
                m_statusTable->item(row, 2)->setText(current);
                
                // Update timestamp
                m_statusTable->item(row, 3)->setText(currentTime);
                
                // Color coding based on status
                if (status == "1") {
                    m_statusTable->item(row, 1)->setBackground(QColor(200, 255, 200)); // Light green for on
                    m_statusTable->item(row, 1)->setText("ON");
                } else {
                    m_statusTable->item(row, 1)->setBackground(QColor(255, 200, 200)); // Light red for off
                    m_statusTable->item(row, 1)->setText("OFF");
                }
                
                // Color coding for current (high current = warmer color)
                int currentValue = current.toInt();
                if (currentValue > 500) {
                    m_statusTable->item(row, 2)->setBackground(QColor(255, 100, 100)); // Red for high current
                } else if (currentValue > 200) {
                    m_statusTable->item(row, 2)->setBackground(QColor(255, 200, 100)); // Orange for medium current
                } else if (currentValue > 0) {
                    m_statusTable->item(row, 2)->setBackground(QColor(255, 255, 200)); // Yellow for low current
                } else {
                    m_statusTable->item(row, 2)->setBackground(QColor(240, 240, 240)); // Gray for no current
                }
                
                break;
            }
        }
    }
}

void MonitorWidget::updateBatteryInfo(const QString &batteryData)
{
    // Example: "Battery: V=28.4V I=-2.6A RSOC=100% RemCap=31320mAh ActCap=30000mAh Cycle=6 Prot=0x0000 FET=0x03 Comm=OK"
    
    QRegularExpression reVoltage("V=([\\d\\.]+)V");
    QRegularExpression reCurrent("I=([\\-\\d\\.]+)A");
    QRegularExpression reRSOC("RSOC=(\\d+)%");
    QRegularExpression reRemCap("RemCap=(\\d+)mAh");
    QRegularExpression reActCap("ActCap=(\\d+)mAh");
    QRegularExpression reCycle("Cycle=(\\d+)");
    QRegularExpression reProt("Prot=(0x[\\da-fA-F]+)");
    QRegularExpression reFET("FET=(0x[\\da-fA-F]+)");
    QRegularExpression reComm("Comm=(\\w+)");
    
    // Update voltage
    QRegularExpressionMatch voltageMatch = reVoltage.match(batteryData);
    if (voltageMatch.hasMatch()) {
        m_voltageLabel->setText(voltageMatch.captured(1) + " V");
    }
    
    // Update current
    QRegularExpressionMatch currentMatch = reCurrent.match(batteryData);
    if (currentMatch.hasMatch()) {
        float current = currentMatch.captured(1).toFloat();
        m_currentLabel->setText(QString::number(current, 'f', 1) + " A");
        
        // Color coding for current
        if (current > 0) {
            m_currentLabel->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #4CAF50; }"); // Green for charging
        } else if (current < 0) {
            m_currentLabel->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #f44336; }"); // Red for discharging
        } else {
            m_currentLabel->setStyleSheet("QLabel { font-size: 14px; font-weight: bold; color: #FF9800; }"); // Orange for idle
        }
    }
    
    // Update RSOC
    QRegularExpressionMatch rsocMatch = reRSOC.match(batteryData);
    if (rsocMatch.hasMatch()) {
        int rsoc = rsocMatch.captured(1).toInt();
        m_currentBatteryLevel = rsoc;  // Store current level for alarm checking
        m_rsocLabel->setText(QString::number(rsoc) + "%");
        m_batteryProgress->setValue(rsoc);
        
        // Update progress bar color based on charge level
        if (rsoc > 80) {
            m_batteryProgress->setStyleSheet(
                "QProgressBar { border: 2px solid grey; border-radius: 5px; text-align: center; }"
                "QProgressBar::chunk { background-color: #4CAF50; }" // Green
            );
        } else if (rsoc > 50) {
            m_batteryProgress->setStyleSheet(
                "QProgressBar { border: 2px solid grey; border-radius: 5px; text-align: center; }"
                "QProgressBar::chunk { background-color: #FF9800; }" // Orange
            );
        } else {
            m_batteryProgress->setStyleSheet(
                "QProgressBar { border: 2px solid grey; border-radius: 5px; text-align: center; }"
                "QProgressBar::chunk { background-color: #f44336; }" // Red
            );
        }
        
        // Check if we should start or stop alarming
        if (rsoc <= m_batteryThreshold && !m_isAlarming) {
            m_isAlarming = true;
            addLogMessage(QString("⚠️ 电池电量报警! 当前电量 %1% 低于阈值 %2%").arg(rsoc).arg(m_batteryThreshold), "ERROR");
        } else if (rsoc > m_batteryThreshold && m_isAlarming) {
            m_isAlarming = false;
            addLogMessage(QString("✅ 电池电量恢复正常: %1%").arg(rsoc), "SUCCESS");
        }
    }
    
    // Update remaining capacity
    QRegularExpressionMatch remCapMatch = reRemCap.match(batteryData);
    if (remCapMatch.hasMatch()) {
        int remCap = remCapMatch.captured(1).toInt();
        m_remCapLabel->setText(QString::number(remCap) + " mAh");
        m_capacityProgress->setValue(remCap);
    }
    
    // Update actual capacity
    QRegularExpressionMatch actCapMatch = reActCap.match(batteryData);
    if (actCapMatch.hasMatch()) {
        m_actCapLabel->setText(actCapMatch.captured(1) + " mAh");
    }
    
    // Update cycle count
    QRegularExpressionMatch cycleMatch = reCycle.match(batteryData);
    if (cycleMatch.hasMatch()) {
        m_cycleLabel->setText(cycleMatch.captured(1));
    }
    
    // Update protection status
    QRegularExpressionMatch protMatch = reProt.match(batteryData);
    if (protMatch.hasMatch()) {
        QString protStatus = protMatch.captured(1);
        m_protLabel->setText(protStatus);
        
        // Color coding for protection status
        if (protStatus == "0x0000") {
            m_protLabel->setStyleSheet("QLabel { color: #4CAF50; font-weight: bold; }"); // Green for normal
        } else {
            m_protLabel->setStyleSheet("QLabel { color: #f44336; font-weight: bold; }"); // Red for protection active
        }
    }
    
    // Update FET status
    QRegularExpressionMatch fetMatch = reFET.match(batteryData);
    if (fetMatch.hasMatch()) {
        m_fetLabel->setText(fetMatch.captured(1));
    }
    
    // Update communication status
    QRegularExpressionMatch commMatch = reComm.match(batteryData);
    if (commMatch.hasMatch()) {
        QString commStatus = commMatch.captured(1);
        m_commLabel->setText(commStatus);
        
        // Color coding for communication status
        if (commStatus == "OK") {
            m_commLabel->setStyleSheet("QLabel { color: #4CAF50; font-weight: bold; }"); // Green for OK
        } else {
            m_commLabel->setStyleSheet("QLabel { color: #f44336; font-weight: bold; }"); // Red for error
        }
    }
}

void MonitorWidget::addLogMessage(const QString &message, const QString &type)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString coloredMessage;
    
    if (type == "ERROR") {
        coloredMessage = QString("<span style='color: red;'>[%1] %2: %3</span>").arg(timestamp).arg(type).arg(message);
    } else if (type == "SUCCESS") {
        coloredMessage = QString("<span style='color: green;'>[%1] %2: %3</span>").arg(timestamp).arg(type).arg(message);
    } else if (type == "SEND") {
        coloredMessage = QString("<span style='color: blue;'>[%1] %2: %3</span>").arg(timestamp).arg(type).arg(message);
    } else if (type == "RECV") {
        coloredMessage = QString("<span style='color: purple;'>[%1] %2: %3</span>").arg(timestamp).arg(type).arg(message);
    } else {
        coloredMessage = QString("<span style='color: black;'>[%1] %2: %3</span>").arg(timestamp).arg(type).arg(message);
    }
    
    m_logTextEdit->append(coloredMessage);
    
    // Auto scroll to bottom
    QTextCursor cursor = m_logTextEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_logTextEdit->setTextCursor(cursor);
}

void MonitorWidget::setupMotorMonitoring()
{
    m_motorTab = new QWidget();
    m_motorTabLayout = new QVBoxLayout(m_motorTab);
    
    // Operation mode display table
    m_operateModeGroup = new QGroupBox("电机运行模式状态", this);
    QVBoxLayout *modeLayout = new QVBoxLayout(m_operateModeGroup);
    
    m_operateModeTable = new QTableWidget(0, 4, this);
    m_operateModeTable->setHorizontalHeaderLabels(QStringList() << "电机名称" << "运行模式" << "使能状态" << "最后更新");
    m_operateModeTable->setAlternatingRowColors(true);
    m_operateModeTable->horizontalHeader()->setStretchLastSection(true);
    m_operateModeTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    
    // 设置固定行高和最小高度，确保至少显示6行内容
    m_operateModeTable->verticalHeader()->setDefaultSectionSize(30);
    m_operateModeTable->setMinimumHeight(30 * 6 + 40); // 6行 * 30像素 + 表头和边距
    m_operateModeTable->setMaximumHeight(30 * 8 + 40); // 最多8行，避免占用太多空间
    
    modeLayout->addWidget(m_operateModeTable);
    m_motorTabLayout->addWidget(m_operateModeGroup);
    
    // Joint state table
    m_motorInfoGroup = new QGroupBox("关节状态详情", this);
    QVBoxLayout *stateLayout = new QVBoxLayout(m_motorInfoGroup);
    
    m_motorStateTable = new QTableWidget(0, 3, this);
    m_motorStateTable->setHorizontalHeaderLabels(QStringList() << "参数名称" << "当前值" << "最后更新");
    m_motorStateTable->setAlternatingRowColors(true);
    m_motorStateTable->horizontalHeader()->setStretchLastSection(true);
    m_motorStateTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    
    // 设置关节状态表格的行高和最小高度
    m_motorStateTable->verticalHeader()->setDefaultSectionSize(25);
    m_motorStateTable->setMinimumHeight(25 * 10 + 40); // 至少显示10行关节数据
    
    stateLayout->addWidget(m_motorStateTable);
    m_motorTabLayout->addWidget(m_motorInfoGroup);
}

void MonitorWidget::motorStateCallback(const sensor_msgs::msg::JointState::SharedPtr msg)
{
    // Update UI in the main thread
    QMetaObject::invokeMethod(this, "onMotorStateReceived", Qt::QueuedConnection, 
                             Q_ARG(sensor_msgs::msg::JointState::SharedPtr, msg));
}

void MonitorWidget::operateModeStateCallback(const eu_motor_control::msg::OperateMode::SharedPtr msg)
{
    // Update UI in the main thread
    QMetaObject::invokeMethod(this, "onOperateModeReceived", Qt::QueuedConnection, 
                             Q_ARG(eu_motor_control::msg::OperateMode::SharedPtr, msg));
}

void MonitorWidget::onMotorStateReceived(const sensor_msgs::msg::JointState::SharedPtr msg)
{
    QString jointNames;
    for (size_t i = 0; i < msg->name.size(); ++i) {
        if (i > 0) jointNames += ", ";
        jointNames += QString::fromStdString(msg->name[i]);
    }
    
    addLogMessage(QString("电机状态更新: %1个关节 [%2]").arg(msg->name.size()).arg(jointNames), "RECV");
    updateMotorStateDisplay(msg);
}

void MonitorWidget::onOperateModeReceived(const eu_motor_control::msg::OperateMode::SharedPtr msg)
{
    QString modeStr = QString("电机: %1, 模式: %2, 使能: %3")
                     .arg(QString::fromStdString(msg->name))
                     .arg(msg->operate_mode)
                     .arg(msg->enable_state ? "是" : "否");
    
    addLogMessage(QString("运行模式: %1").arg(modeStr), "RECV");
    updateOperateModeDisplay(msg);
}

void MonitorWidget::updateMotorStateDisplay(const sensor_msgs::msg::JointState::SharedPtr msg)
{
    QString currentTime = QDateTime::currentDateTime().toString("hh:mm:ss");
    
    // Process each joint
    for (size_t i = 0; i < msg->name.size(); ++i) {
        QString jointName = QString::fromStdString(msg->name[i]);
        
        // Position
        if (i < msg->position.size()) {
            QString paramName = jointName + "_position";
            QString paramValue = QString::number(msg->position[i], 'f', 3) + " rad";
            updateMotorTableRow(paramName, paramValue, currentTime, "position");
        }
        
        // Velocity
        if (i < msg->velocity.size()) {
            QString paramName = jointName + "_velocity";
            QString paramValue = QString::number(msg->velocity[i], 'f', 3) + " rad/s";
            updateMotorTableRow(paramName, paramValue, currentTime, "velocity");
        }
        
        // Effort (Torque)
        if (i < msg->effort.size()) {
            QString paramName = jointName + "_effort";
            QString paramValue = QString::number(msg->effort[i], 'f', 3) + " Nm";
            updateMotorTableRow(paramName, paramValue, currentTime, "effort");
        }
    }
}

void MonitorWidget::updateOperateModeDisplay(const eu_motor_control::msg::OperateMode::SharedPtr msg)
{
    QString motorName = QString::fromStdString(msg->name);
    QString modeText = QString("模式%1").arg(msg->operate_mode);
    QString enableText = msg->enable_state ? "已使能" : "未使能";
    QString currentTime = QDateTime::currentDateTime().toString("hh:mm:ss");
    
    // Find existing row or create new one
    int row = -1;
    for (int i = 0; i < m_operateModeTable->rowCount(); ++i) {
        if (m_operateModeTable->item(i, 0) && m_operateModeTable->item(i, 0)->text() == motorName) {
            row = i;
            break;
        }
    }
    
    if (row == -1) {
        // Create new row
        row = m_operateModeTable->rowCount();
        m_operateModeTable->insertRow(row);
        m_operateModeTable->setItem(row, 0, new QTableWidgetItem(motorName));
        m_operateModeTable->setItem(row, 1, new QTableWidgetItem(modeText));
        m_operateModeTable->setItem(row, 2, new QTableWidgetItem(enableText));
        m_operateModeTable->setItem(row, 3, new QTableWidgetItem(currentTime));
    } else {
        // Update existing row
        m_operateModeTable->item(row, 1)->setText(modeText);
        m_operateModeTable->item(row, 2)->setText(enableText);
        m_operateModeTable->item(row, 3)->setText(currentTime);
    }
    
    // Color coding based on operation mode and enable state
    QColor backgroundColor;
    QColor textColor = QColor(Qt::black);
    
    if (!msg->enable_state) {
        // Disabled state
        backgroundColor = QColor(240, 240, 240); // Light gray
        textColor = QColor(102, 102, 102); // Dark gray text
    } else {
        // Color coding based on operate_mode value
        switch (msg->operate_mode) {
            case 0: // 停止或空闲
                backgroundColor = QColor(245, 245, 245); // Very light gray
                break;
            case 1: // 初始化
                backgroundColor = QColor(255, 243, 224); // Light orange
                break;
            case 2: case 3: case 6: case 8: // 各种运行模式
                backgroundColor = QColor(232, 245, 232); // Light green
                break;
            case -1: case -2: case -3: // 错误状态
                backgroundColor = QColor(255, 232, 232); // Light red
                textColor = QColor(244, 67, 54); // Red text
                break;
            default:
                backgroundColor = QColor(240, 248, 255); // Light blue
                break;
        }
    }
    
    // Apply colors to all cells in the row
    for (int col = 0; col < m_operateModeTable->columnCount(); ++col) {
        if (m_operateModeTable->item(row, col)) {
            m_operateModeTable->item(row, col)->setBackground(backgroundColor);
            m_operateModeTable->item(row, col)->setForeground(textColor);
        }
    }
    
    // Make the mode and enable columns bold if active
    if (msg->enable_state && msg->operate_mode > 0) {
        QFont boldFont = m_operateModeTable->item(row, 1)->font();
        boldFont.setBold(true);
        m_operateModeTable->item(row, 1)->setFont(boldFont);
        m_operateModeTable->item(row, 2)->setFont(boldFont);
    }
}

void MonitorWidget::updateMotorTableRow(const QString &paramName, const QString &paramValue, 
                                      const QString &currentTime, const QString &paramType)
{
    // Find existing row or create new one
    int row = -1;
    for (int i = 0; i < m_motorStateTable->rowCount(); ++i) {
        if (m_motorStateTable->item(i, 0) && m_motorStateTable->item(i, 0)->text() == paramName) {
            row = i;
            break;
        }
    }
    
    if (row == -1) {
        // Create new row
        row = m_motorStateTable->rowCount();
        m_motorStateTable->insertRow(row);
        m_motorStateTable->setItem(row, 0, new QTableWidgetItem(paramName));
        m_motorStateTable->setItem(row, 1, new QTableWidgetItem(paramValue));
        m_motorStateTable->setItem(row, 2, new QTableWidgetItem(currentTime));
    } else {
        // Update existing row
        m_motorStateTable->item(row, 1)->setText(paramValue);
        m_motorStateTable->item(row, 2)->setText(currentTime);
    }
    
    // Color coding based on parameter type
    if (paramType == "position") {
        m_motorStateTable->item(row, 1)->setBackground(QColor(200, 255, 200)); // Light green for position
    } else if (paramType == "velocity") {
        m_motorStateTable->item(row, 1)->setBackground(QColor(200, 220, 255)); // Light blue for velocity
    } else if (paramType == "effort") {
        m_motorStateTable->item(row, 1)->setBackground(QColor(255, 220, 200)); // Light orange for effort/torque
    } else {
        m_motorStateTable->item(row, 1)->setBackground(QColor(240, 240, 240)); // Light gray for others
    }
}

void MonitorWidget::onMotorModeChanged(int index)
{
    // This function can be implemented later if needed for motor mode switching
    Q_UNUSED(index);
}

void MonitorWidget::onBatteryAlarm()
{
    if (m_isAlarming) {
        // Check if alarm is still needed
        if (m_currentBatteryLevel > m_batteryThreshold) {
            m_isAlarming = false;
            m_alarmStatusLabel->setText("正常");
            m_alarmStatusLabel->setStyleSheet("color: green;");
            return;
        }
        
        // Flash red light for 500ms
        flashRedLight();
        
        // Update alarm status
        m_alarmStatusLabel->setText(QString("🚨 报警中! 电量 %1% ≤ %2%").arg(m_currentBatteryLevel).arg(m_batteryThreshold));
        m_alarmStatusLabel->setStyleSheet("color: red; font-weight: bold;");
    }
}

void MonitorWidget::flashRedLight()
{
    // Set entire interface to red background
    this->setStyleSheet("QWidget { background-color: rgba(255, 0, 0, 0.3); }");
    
    // Start timer to restore normal background after 500ms
    m_flashTimer->start(500);
}

void MonitorWidget::stopFlashingLight()
{
    // Restore normal background
    this->setStyleSheet("");
}

void MonitorWidget::onBatteryThresholdChanged()
{
    bool ok;
    int newThreshold = m_thresholdEdit->text().toInt(&ok);
    
    if (ok && newThreshold >= 0 && newThreshold <= 100) {
        m_batteryThreshold = newThreshold;
        m_thresholdStatusLabel->setText(QString("当前阈值: %1%").arg(newThreshold));
        addLogMessage(QString("电池报警阈值已设置为 %1%").arg(newThreshold), "INFO");
        
        // Update alarm status immediately
        if (m_currentBatteryLevel <= m_batteryThreshold && !m_isAlarming) {
            m_isAlarming = true;
            addLogMessage(QString("⚠️ 电池电量报警! 当前电量 %1% 低于新阈值 %2%").arg(m_currentBatteryLevel).arg(m_batteryThreshold), "ERROR");
        } else if (m_currentBatteryLevel > m_batteryThreshold && m_isAlarming) {
            m_isAlarming = false;
            m_alarmStatusLabel->setText("正常");
            m_alarmStatusLabel->setStyleSheet("color: green;");
            addLogMessage(QString("✅ 电池电量高于新阈值，报警解除"), "SUCCESS");
        }
    } else {
        addLogMessage("无效的阈值设置，请输入 0-100 之间的数值", "ERROR");
        m_thresholdEdit->setText(QString::number(m_batteryThreshold)); // Reset to current value
    }
}

// Serial port methods implementation
bool MonitorWidget::initializeSerialPort()
{
    if (m_serialPort) {
        closeSerialPort();
    }
    
    m_serialPort = new QSerialPort("/dev/ttyUSB0", this);
    
    // Configure serial port
    m_serialPort->setBaudRate(QSerialPort::Baud115200);
    m_serialPort->setDataBits(QSerialPort::Data8);
    m_serialPort->setParity(QSerialPort::NoParity);
    m_serialPort->setStopBits(QSerialPort::OneStop);
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);
    
    // Connect error signal
    connect(m_serialPort, QOverload<QSerialPort::SerialPortError>::of(&QSerialPort::errorOccurred),
            this, &MonitorWidget::onSerialPortError);
    
    // Try to open the port
    if (m_serialPort->open(QIODevice::ReadWrite)) {
        addLogMessage(QString("串口 %1 打开成功 (波特率: %2)").arg(m_serialPort->portName()).arg(m_serialPort->baudRate()), "SUCCESS");
        return true;
    } else {
        addLogMessage(QString("串口 %1 打开失败: %2").arg(m_serialPort->portName()).arg(m_serialPort->errorString()), "ERROR");
        delete m_serialPort;
        m_serialPort = nullptr;
        return false;
    }
}

void MonitorWidget::closeSerialPort()
{
    if (m_serialPort) {
        if (m_serialPort->isOpen()) {
            m_serialPort->close();
            addLogMessage("串口已关闭", "INFO");
        }
        delete m_serialPort;
        m_serialPort = nullptr;
    }
}

bool MonitorWidget::sendModbusCommand(quint8 slave, quint16 addr, bool on)
{
    if (!m_serialPort || !m_serialPort->isOpen()) {
        addLogMessage("串口未打开，尝试重新初始化...", "WARNING");
        if (!initializeSerialPort()) {
            addLogMessage("串口初始化失败，无法发送Modbus命令", "ERROR");
            return false;
        }
    }
    
    QByteArray frame = build_modbus_write_coil(slave, addr, on);
    
    qint64 bytesWritten = m_serialPort->write(frame);
    if (bytesWritten == frame.size()) {
        m_serialPort->flush(); // Ensure data is sent immediately
        addLogMessage(QString("Modbus命令发送成功: 从站=%1, 地址=%2, 值=%3, 帧=%4")
                     .arg(slave).arg(addr).arg(on ? "ON" : "OFF")
                     .arg(QString(frame.toHex(' ').toUpper())), "SUCCESS");
        return true;
    } else {
        addLogMessage(QString("Modbus命令发送失败: 期望写入%1字节，实际写入%2字节")
                     .arg(frame.size()).arg(bytesWritten), "ERROR");
        return false;
    }
}

void MonitorWidget::onSerialPortError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return; // No error
    }
    
    QString errorString;
    switch (error) {
        case QSerialPort::DeviceNotFoundError:
            errorString = "设备未找到";
            break;
        case QSerialPort::PermissionError:
            errorString = "权限错误";
            break;
        case QSerialPort::OpenError:
            errorString = "打开错误";
            break;
        case QSerialPort::WriteError:
            errorString = "写入错误";
            break;
        case QSerialPort::ReadError:
            errorString = "读取错误";
            break;
        case QSerialPort::ResourceError:
            errorString = "资源错误";
            break;
        case QSerialPort::UnsupportedOperationError:
            errorString = "不支持的操作";
            break;
        case QSerialPort::TimeoutError:
            errorString = "超时错误";
            break;
        default:
            errorString = "未知错误";
            break;
    }
    
    addLogMessage(QString("串口错误: %1 (%2)").arg(errorString).arg(m_serialPort ? m_serialPort->errorString() : ""), "ERROR");
    
    // Try to recover from certain errors
    if (error == QSerialPort::ResourceError || error == QSerialPort::DeviceNotFoundError) {
        addLogMessage("尝试重新初始化串口...", "INFO");
        closeSerialPort();
        QTimer::singleShot(1000, this, &MonitorWidget::initializeSerialPort); // Retry after 1 second
    }
}
