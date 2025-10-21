#!/bin/bash

# 数据模拟器 - 生成示例数据用于测试监控界面
# 模拟GPIO状态和电池信息

echo "==================================="
echo "    数据模拟服务器"
echo "    端口: 8080"
echo "    模拟GPIO和电池数据"
echo "==================================="

# 检查端口是否被占用
if netstat -tuln | grep -q ":8080 "; then
    echo "警告: 端口8080已被占用"
    netstat -tuln | grep ":8080 "
    exit 1
fi

echo "启动数据模拟服务器..."
echo "将定期发送GPIO状态和电池信息"
echo "按Ctrl+C停止服务器"

# 创建临时FIFO管道
FIFO_PATH="/tmp/monitor_data_$$"
mkfifo "$FIFO_PATH"

# 后台数据生成器
generate_data() {
    while true; do
        # 生成随机GPIO数据
        pb14_current=$((RANDOM % 200))
        pb15_current=$((RANDOM % 50))
        pc6_current=$((700 + RANDOM % 100))
        pc7_current=$((750 + RANDOM % 100))
        pc8_current=$((RANDOM % 20))
        pc9_current=$((RANDOM % 20))
        pa8_current=$((130 + RANDOM % 50))
        
        echo "Status: PB14=1(${pb14_current}mA) PB15=1(${pb15_current}mA) PC6=1(${pc6_current}mA) PC7=1(${pc7_current}mA) PC8=1(${pc8_current}mA) PC9=1(${pc9_current}mA) PA8=1(${pa8_current}mA)"
        
        # 生成随机电池数据
        voltage=$(echo "scale=1; 28.0 + $(echo "scale=1; $RANDOM / 32767 * 1.0" | bc)" | bc)
        current=$(echo "scale=1; -3.0 + $(echo "scale=1; $RANDOM / 32767 * 2.0" | bc)" | bc)
        rsoc=$((95 + RANDOM % 6))  # 95-100%
        rem_cap=$((30000 + RANDOM % 2000))
        act_cap=30000
        cycle=6
        
        echo "Battery: V=${voltage}V I=${current}A RSOC=${rsoc}% RemCap=${rem_cap}mAh ActCap=${act_cap}mAh Cycle=${cycle} Prot=0x0000 FET=0x03 Comm=OK"
        
        sleep 2  # 每2秒发送一次数据
    done > "$FIFO_PATH" &
}

# 启动数据生成器
generate_data
DATA_PID=$!

# 清理函数
cleanup() {
    echo "停止服务器..."
    kill $DATA_PID 2>/dev/null
    rm -f "$FIFO_PATH"
    exit 0
}

# 设置信号处理
trap cleanup INT TERM

# 启动netcat服务器，从FIFO读取数据
nc -l -p 8080 -k < "$FIFO_PATH"
