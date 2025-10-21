/****************************************************************************
** Meta object code from reading C++ file 'monitor_widget.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../include/monitor_widget.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'monitor_widget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MonitorWidget_t {
    QByteArrayData data[29];
    char stringdata0[500];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MonitorWidget_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MonitorWidget_t qt_meta_stringdata_MonitorWidget = {
    {
QT_MOC_LITERAL(0, 0, 13), // "MonitorWidget"
QT_MOC_LITERAL(1, 14, 15), // "connectToServer"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 20), // "disconnectFromServer"
QT_MOC_LITERAL(4, 52, 11), // "sendCommand"
QT_MOC_LITERAL(5, 64, 8), // "clearLog"
QT_MOC_LITERAL(6, 73, 25), // "onConnectionStatusChanged"
QT_MOC_LITERAL(7, 99, 9), // "connected"
QT_MOC_LITERAL(8, 109, 14), // "onDataReceived"
QT_MOC_LITERAL(9, 124, 4), // "data"
QT_MOC_LITERAL(10, 129, 7), // "onError"
QT_MOC_LITERAL(11, 137, 5), // "error"
QT_MOC_LITERAL(12, 143, 22), // "updateConnectionStatus"
QT_MOC_LITERAL(13, 166, 11), // "autoConnect"
QT_MOC_LITERAL(14, 178, 18), // "motorStateCallback"
QT_MOC_LITERAL(15, 197, 39), // "sensor_msgs::msg::JointState:..."
QT_MOC_LITERAL(16, 237, 3), // "msg"
QT_MOC_LITERAL(17, 241, 24), // "operateModeStateCallback"
QT_MOC_LITERAL(18, 266, 45), // "eu_motor_control::msg::Operat..."
QT_MOC_LITERAL(19, 312, 20), // "onMotorStateReceived"
QT_MOC_LITERAL(20, 333, 21), // "onOperateModeReceived"
QT_MOC_LITERAL(21, 355, 18), // "onMotorModeChanged"
QT_MOC_LITERAL(22, 374, 5), // "index"
QT_MOC_LITERAL(23, 380, 14), // "onBatteryAlarm"
QT_MOC_LITERAL(24, 395, 13), // "flashRedLight"
QT_MOC_LITERAL(25, 409, 17), // "stopFlashingLight"
QT_MOC_LITERAL(26, 427, 25), // "onBatteryThresholdChanged"
QT_MOC_LITERAL(27, 453, 17), // "onSerialPortError"
QT_MOC_LITERAL(28, 471, 28) // "QSerialPort::SerialPortError"

    },
    "MonitorWidget\0connectToServer\0\0"
    "disconnectFromServer\0sendCommand\0"
    "clearLog\0onConnectionStatusChanged\0"
    "connected\0onDataReceived\0data\0onError\0"
    "error\0updateConnectionStatus\0autoConnect\0"
    "motorStateCallback\0"
    "sensor_msgs::msg::JointState::SharedPtr\0"
    "msg\0operateModeStateCallback\0"
    "eu_motor_control::msg::OperateMode::SharedPtr\0"
    "onMotorStateReceived\0onOperateModeReceived\0"
    "onMotorModeChanged\0index\0onBatteryAlarm\0"
    "flashRedLight\0stopFlashingLight\0"
    "onBatteryThresholdChanged\0onSerialPortError\0"
    "QSerialPort::SerialPortError"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MonitorWidget[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      19,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,  109,    2, 0x08 /* Private */,
       3,    0,  110,    2, 0x08 /* Private */,
       4,    0,  111,    2, 0x08 /* Private */,
       5,    0,  112,    2, 0x08 /* Private */,
       6,    1,  113,    2, 0x08 /* Private */,
       8,    1,  116,    2, 0x08 /* Private */,
      10,    1,  119,    2, 0x08 /* Private */,
      12,    0,  122,    2, 0x08 /* Private */,
      13,    0,  123,    2, 0x08 /* Private */,
      14,    1,  124,    2, 0x08 /* Private */,
      17,    1,  127,    2, 0x08 /* Private */,
      19,    1,  130,    2, 0x08 /* Private */,
      20,    1,  133,    2, 0x08 /* Private */,
      21,    1,  136,    2, 0x08 /* Private */,
      23,    0,  139,    2, 0x08 /* Private */,
      24,    0,  140,    2, 0x08 /* Private */,
      25,    0,  141,    2, 0x08 /* Private */,
      26,    0,  142,    2, 0x08 /* Private */,
      27,    1,  143,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,    7,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,   11,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 15,   16,
    QMetaType::Void, 0x80000000 | 18,   16,
    QMetaType::Void, 0x80000000 | 15,   16,
    QMetaType::Void, 0x80000000 | 18,   16,
    QMetaType::Void, QMetaType::Int,   22,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 28,   11,

       0        // eod
};

void MonitorWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MonitorWidget *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->connectToServer(); break;
        case 1: _t->disconnectFromServer(); break;
        case 2: _t->sendCommand(); break;
        case 3: _t->clearLog(); break;
        case 4: _t->onConnectionStatusChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 5: _t->onDataReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: _t->onError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 7: _t->updateConnectionStatus(); break;
        case 8: _t->autoConnect(); break;
        case 9: _t->motorStateCallback((*reinterpret_cast< const sensor_msgs::msg::JointState::SharedPtr(*)>(_a[1]))); break;
        case 10: _t->operateModeStateCallback((*reinterpret_cast< const eu_motor_control::msg::OperateMode::SharedPtr(*)>(_a[1]))); break;
        case 11: _t->onMotorStateReceived((*reinterpret_cast< const sensor_msgs::msg::JointState::SharedPtr(*)>(_a[1]))); break;
        case 12: _t->onOperateModeReceived((*reinterpret_cast< const eu_motor_control::msg::OperateMode::SharedPtr(*)>(_a[1]))); break;
        case 13: _t->onMotorModeChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 14: _t->onBatteryAlarm(); break;
        case 15: _t->flashRedLight(); break;
        case 16: _t->stopFlashingLight(); break;
        case 17: _t->onBatteryThresholdChanged(); break;
        case 18: _t->onSerialPortError((*reinterpret_cast< QSerialPort::SerialPortError(*)>(_a[1]))); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MonitorWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_MonitorWidget.data,
    qt_meta_data_MonitorWidget,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MonitorWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MonitorWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MonitorWidget.stringdata0))
        return static_cast<void*>(this);
    if (!strcmp(_clname, "rclcpp::Node"))
        return static_cast< rclcpp::Node*>(this);
    return QWidget::qt_metacast(_clname);
}

int MonitorWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 19)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 19;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 19)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 19;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
