#ifndef MONITOR_WIDGET_H
#define MONITOR_WIDGET_H

#include <QtWidgets/QWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QTabWidget>
#include <QtCore/QTimer>
#include <QtNetwork/QTcpSocket>
#include <QtNetwork/QUdpSocket>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtCore/QDateTime>
#include <QtCore/QRegularExpression>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <std_msgs/msg/float64.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <eu_motor_control/msg/operate_mode.hpp>
#include <QtSerialPort/QSerialPort>
#include "../src/modbus_util.h"
class NetworkMonitor;

class MonitorWidget : public QWidget, public rclcpp::Node
{
    Q_OBJECT

public:
    explicit MonitorWidget(QWidget *parent = nullptr);
    ~MonitorWidget();

private slots:
    void connectToServer();
    void disconnectFromServer();
    void sendCommand();
    void clearLog();
    void onConnectionStatusChanged(bool connected);
    void onDataReceived(const QString &data);
    void onError(const QString &error);
    void updateConnectionStatus();
    void autoConnect();
    
    // ROS2 callbacks and slots
    void motorStateCallback(const sensor_msgs::msg::JointState::SharedPtr msg);
    void operateModeStateCallback(const eu_motor_control::msg::OperateMode::SharedPtr msg);
    void onMotorStateReceived(const sensor_msgs::msg::JointState::SharedPtr msg);
    void onOperateModeReceived(const eu_motor_control::msg::OperateMode::SharedPtr msg);
    void onMotorModeChanged(int index);
    
    // Battery alarm slots
    void onBatteryAlarm();
    void flashRedLight();
    void stopFlashingLight();
    void onBatteryThresholdChanged();
    
    // Serial port slots
    void onSerialPortError(QSerialPort::SerialPortError error);

private:
    void setupUI();
    void setupConnections();
    void addLogMessage(const QString &message, const QString &type = "INFO");
    void parseAndDisplayData(const QString &data);
    void updateStatusTable(const QString &statusData);
    void updateBatteryInfo(const QString &batteryData);
    void setupStatusTable();
    void setupBatteryDisplay();
    void setupMotorMonitoring();
    void updateMotorStateDisplay(const sensor_msgs::msg::JointState::SharedPtr msg);
    void updateOperateModeDisplay(const eu_motor_control::msg::OperateMode::SharedPtr msg);
    void updateMotorTableRow(const QString &paramName, const QString &paramValue, 
                           const QString &currentTime, const QString &paramType);
    
    // Serial port methods
    bool initializeSerialPort();
    void closeSerialPort();
    bool sendModbusCommand(quint8 slave, quint16 addr, bool on);

    // UI Components
    QVBoxLayout *m_mainLayout;
    QSplitter *m_mainSplitter;
    
    // Connection Group
    QGroupBox *m_connectionGroup;
    QGridLayout *m_connectionLayout;
    QLineEdit *m_ipEdit;
    QLineEdit *m_portEdit;
    QPushButton *m_connectBtn;
    QPushButton *m_disconnectBtn;
    QLabel *m_statusLabel;
    
    // Control Group
    QGroupBox *m_controlGroup;
    QHBoxLayout *m_controlLayout;
    QLineEdit *m_commandEdit;
    QPushButton *m_sendBtn;
    QPushButton *m_clearBtn;
    
    // Main Content Area
    QTabWidget *m_tabWidget;
    
    // Status Monitoring Tab
    QWidget *m_statusTab;
    QVBoxLayout *m_statusTabLayout;
    QHBoxLayout *m_statusTabHLayout; // 横向分区布局
    QTableWidget *m_statusTable; // 以太网控制
    QTableWidget *m_modbusStatusTable; // 串口Modbus控制
    
    // Motor Monitoring Tab
    QWidget *m_motorTab;
    QVBoxLayout *m_motorTabLayout;
    QTableWidget *m_motorStateTable;
    QTableWidget *m_operateModeTable;
    QGroupBox *m_motorInfoGroup;
    QGroupBox *m_operateModeGroup;
    
    // Battery Monitoring Tab
    QWidget *m_batteryTab;
    QVBoxLayout *m_batteryTabLayout;
    QGridLayout *m_batteryLayout;
    QLabel *m_voltageLabel;
    QLabel *m_currentLabel;
    QLabel *m_rsocLabel;
    QLabel *m_remCapLabel;
    QLabel *m_actCapLabel;
    QLabel *m_cycleLabel;
    QLabel *m_protLabel;
    QLabel *m_fetLabel;
    QLabel *m_commLabel;
    QProgressBar *m_batteryProgress;
    QProgressBar *m_capacityProgress;
    
    // Battery Alarm Components
    QGroupBox *m_alarmGroup;
    QGridLayout *m_alarmLayout;
    QLineEdit *m_thresholdEdit;
    QPushButton *m_setThresholdBtn;
    QLabel *m_thresholdStatusLabel;
    QLabel *m_alarmStatusLabel;
    
    // Log Tab
    QWidget *m_logTab;
    QVBoxLayout *m_logTabLayout;
    QTextEdit *m_logTextEdit;
    
    // Network Monitor
    NetworkMonitor *m_networkMonitor;
    
    // Status Timer
    QTimer *m_statusTimer;
    QTimer *m_autoConnectTimer;
    QTimer *m_rosSpinTimer;
    QTimer *m_alarmTimer;
    QTimer *m_flashTimer;
    
    // ROS2 Subscribers
    rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr m_motorStateSubscriber;
    rclcpp::Subscription<eu_motor_control::msg::OperateMode>::SharedPtr m_operateModeStateSubscriber;
    
    // Default connection settings
    QString m_defaultIp;
    int m_defaultPort;
    bool m_autoConnectEnabled;
    
    // Battery alarm settings
    int m_batteryThreshold;
    int m_currentBatteryLevel;
    bool m_isAlarming;
    bool m_isFlashing;
    QString m_originalStyleSheet;

    QSerialPort* m_serialPort;
};

#endif // MONITOR_WIDGET_H
