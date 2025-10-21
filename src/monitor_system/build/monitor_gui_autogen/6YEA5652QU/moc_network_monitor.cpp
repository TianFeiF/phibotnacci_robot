/****************************************************************************
** Meta object code from reading C++ file 'network_monitor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../include/network_monitor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'network_monitor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_NetworkMonitor_t {
    QByteArrayData data[30];
    char stringdata0[379];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NetworkMonitor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NetworkMonitor_t qt_meta_stringdata_NetworkMonitor = {
    {
QT_MOC_LITERAL(0, 0, 14), // "NetworkMonitor"
QT_MOC_LITERAL(1, 15, 23), // "connectionStatusChanged"
QT_MOC_LITERAL(2, 39, 0), // ""
QT_MOC_LITERAL(3, 40, 9), // "connected"
QT_MOC_LITERAL(4, 50, 12), // "dataReceived"
QT_MOC_LITERAL(5, 63, 4), // "data"
QT_MOC_LITERAL(6, 68, 13), // "errorOccurred"
QT_MOC_LITERAL(7, 82, 5), // "error"
QT_MOC_LITERAL(8, 88, 13), // "connectToHost"
QT_MOC_LITERAL(9, 102, 2), // "ip"
QT_MOC_LITERAL(10, 105, 4), // "port"
QT_MOC_LITERAL(11, 110, 14), // "ConnectionType"
QT_MOC_LITERAL(12, 125, 4), // "type"
QT_MOC_LITERAL(13, 130, 18), // "disconnectFromHost"
QT_MOC_LITERAL(14, 149, 8), // "sendData"
QT_MOC_LITERAL(15, 158, 15), // "sendHttpRequest"
QT_MOC_LITERAL(16, 174, 8), // "endpoint"
QT_MOC_LITERAL(17, 183, 11), // "isConnected"
QT_MOC_LITERAL(18, 195, 17), // "getConnectionInfo"
QT_MOC_LITERAL(19, 213, 14), // "onTcpConnected"
QT_MOC_LITERAL(20, 228, 17), // "onTcpDisconnected"
QT_MOC_LITERAL(21, 246, 10), // "onTcpError"
QT_MOC_LITERAL(22, 257, 28), // "QAbstractSocket::SocketError"
QT_MOC_LITERAL(23, 286, 14), // "onTcpReadyRead"
QT_MOC_LITERAL(24, 301, 14), // "onUdpReadyRead"
QT_MOC_LITERAL(25, 316, 10), // "onUdpError"
QT_MOC_LITERAL(26, 327, 14), // "onHttpFinished"
QT_MOC_LITERAL(27, 342, 14), // "QNetworkReply*"
QT_MOC_LITERAL(28, 357, 5), // "reply"
QT_MOC_LITERAL(29, 363, 15) // "checkConnection"

    },
    "NetworkMonitor\0connectionStatusChanged\0"
    "\0connected\0dataReceived\0data\0errorOccurred\0"
    "error\0connectToHost\0ip\0port\0ConnectionType\0"
    "type\0disconnectFromHost\0sendData\0"
    "sendHttpRequest\0endpoint\0isConnected\0"
    "getConnectionInfo\0onTcpConnected\0"
    "onTcpDisconnected\0onTcpError\0"
    "QAbstractSocket::SocketError\0"
    "onTcpReadyRead\0onUdpReadyRead\0onUdpError\0"
    "onHttpFinished\0QNetworkReply*\0reply\0"
    "checkConnection"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NetworkMonitor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      19,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  109,    2, 0x06 /* Public */,
       4,    1,  112,    2, 0x06 /* Public */,
       6,    1,  115,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       8,    3,  118,    2, 0x0a /* Public */,
       8,    2,  125,    2, 0x2a /* Public | MethodCloned */,
      13,    0,  130,    2, 0x0a /* Public */,
      14,    1,  131,    2, 0x0a /* Public */,
      15,    1,  134,    2, 0x0a /* Public */,
      15,    0,  137,    2, 0x2a /* Public | MethodCloned */,
      17,    0,  138,    2, 0x0a /* Public */,
      18,    0,  139,    2, 0x0a /* Public */,
      19,    0,  140,    2, 0x08 /* Private */,
      20,    0,  141,    2, 0x08 /* Private */,
      21,    1,  142,    2, 0x08 /* Private */,
      23,    0,  145,    2, 0x08 /* Private */,
      24,    0,  146,    2, 0x08 /* Private */,
      25,    1,  147,    2, 0x08 /* Private */,
      26,    1,  150,    2, 0x08 /* Private */,
      29,    0,  153,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void, QMetaType::QString,    5,
    QMetaType::Void, QMetaType::QString,    7,

 // slots: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::Int, 0x80000000 | 11,    9,   10,   12,
    QMetaType::Void, QMetaType::QString, QMetaType::Int,    9,   10,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    5,
    QMetaType::Void, QMetaType::QString,   16,
    QMetaType::Void,
    QMetaType::Bool,
    QMetaType::QString,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 22,    7,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 22,    7,
    QMetaType::Void, 0x80000000 | 27,   28,
    QMetaType::Void,

       0        // eod
};

void NetworkMonitor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<NetworkMonitor *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->connectionStatusChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->dataReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->connectToHost((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< ConnectionType(*)>(_a[3]))); break;
        case 4: _t->connectToHost((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 5: _t->disconnectFromHost(); break;
        case 6: _t->sendData((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 7: _t->sendHttpRequest((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 8: _t->sendHttpRequest(); break;
        case 9: { bool _r = _t->isConnected();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 10: { QString _r = _t->getConnectionInfo();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 11: _t->onTcpConnected(); break;
        case 12: _t->onTcpDisconnected(); break;
        case 13: _t->onTcpError((*reinterpret_cast< QAbstractSocket::SocketError(*)>(_a[1]))); break;
        case 14: _t->onTcpReadyRead(); break;
        case 15: _t->onUdpReadyRead(); break;
        case 16: _t->onUdpError((*reinterpret_cast< QAbstractSocket::SocketError(*)>(_a[1]))); break;
        case 17: _t->onHttpFinished((*reinterpret_cast< QNetworkReply*(*)>(_a[1]))); break;
        case 18: _t->checkConnection(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 13:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QAbstractSocket::SocketError >(); break;
            }
            break;
        case 16:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QAbstractSocket::SocketError >(); break;
            }
            break;
        case 17:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QNetworkReply* >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (NetworkMonitor::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&NetworkMonitor::connectionStatusChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (NetworkMonitor::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&NetworkMonitor::dataReceived)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (NetworkMonitor::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&NetworkMonitor::errorOccurred)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject NetworkMonitor::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_NetworkMonitor.data,
    qt_meta_data_NetworkMonitor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *NetworkMonitor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NetworkMonitor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_NetworkMonitor.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int NetworkMonitor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 19)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 19;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 19)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 19;
    }
    return _id;
}

// SIGNAL 0
void NetworkMonitor::connectionStatusChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void NetworkMonitor::dataReceived(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void NetworkMonitor::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
