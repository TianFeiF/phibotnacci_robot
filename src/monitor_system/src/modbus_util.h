#ifndef MODBUS_UTIL_H
#define MODBUS_UTIL_H
#include <QByteArray>
#include <cstdint>

// 计算Modbus RTU CRC16
inline quint16 modbus_crc16(const QByteArray &data) {
    quint16 crc = 0xFFFF;
    for (int i = 0; i < data.size(); ++i) {
        crc ^= static_cast<quint8>(data[i]);
        for (int j = 0; j < 8; ++j) {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc = crc >> 1;
        }
    }
    return crc;
}

// 组装modbus写单线圈命令
inline QByteArray build_modbus_write_coil(quint8 slave, quint16 addr, bool on) {
    QByteArray frame;
    frame.append(static_cast<char>(slave)); // 设备地址
    frame.append(0x05); // 功能码
    frame.append(static_cast<char>(addr >> 8));
    frame.append(static_cast<char>(addr & 0xFF));
    if (on) {
        frame.append((char)0xFF);
        frame.append((char)0x00);
    } else {
        frame.append((char)0x00);
        frame.append((char)0x00);
    }
    quint16 crc = modbus_crc16(frame);
    frame.append(static_cast<char>(crc & 0xFF));
    frame.append(static_cast<char>(crc >> 8));
    return frame;
}

#endif // MODBUS_UTIL_H
