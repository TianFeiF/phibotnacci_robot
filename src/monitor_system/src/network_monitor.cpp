#include "../include/network_monitor.h"
#include <QtCore/QDebug>
#include <QtCore/QUrl>

NetworkMonitor::NetworkMonitor(QObject *parent)
    : QObject(parent)
    , m_tcpSocket(nullptr)
    , m_udpSocket(nullptr)
    , m_networkManager(nullptr)
    , m_currentPort(0)
    , m_connectionType(TCP_CONNECTION)
    , m_isConnected(false)
    , m_connectionTimer(nullptr)
{
    // Initialize network components
    m_tcpSocket = new QTcpSocket(this);
    m_udpSocket = new QUdpSocket(this);
    m_networkManager = new QNetworkAccessManager(this);
    
    // Setup TCP connections
    connect(m_tcpSocket, &QTcpSocket::connected, this, &NetworkMonitor::onTcpConnected);
    connect(m_tcpSocket, &QTcpSocket::disconnected, this, &NetworkMonitor::onTcpDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(m_tcpSocket, &QAbstractSocket::errorOccurred, this, &NetworkMonitor::onTcpError);
#else
    connect(m_tcpSocket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &NetworkMonitor::onTcpError);
#endif
    connect(m_tcpSocket, &QTcpSocket::readyRead, this, &NetworkMonitor::onTcpReadyRead);
    
    // Setup UDP connections
    connect(m_udpSocket, &QUdpSocket::readyRead, this, &NetworkMonitor::onUdpReadyRead);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(m_udpSocket, &QAbstractSocket::errorOccurred, this, &NetworkMonitor::onUdpError);
#else
    connect(m_udpSocket, QOverload<QAbstractSocket::SocketError>::of(&QUdpSocket::error),
            this, &NetworkMonitor::onUdpError);
#endif
    
    // Setup HTTP connections
    connect(m_networkManager, &QNetworkAccessManager::finished,
            this, &NetworkMonitor::onHttpFinished);
    
    // Setup connection monitor timer
    m_connectionTimer = new QTimer(this);
    connect(m_connectionTimer, &QTimer::timeout, this, &NetworkMonitor::checkConnection);
    m_connectionTimer->setInterval(5000); // Check every 5 seconds
}

NetworkMonitor::~NetworkMonitor()
{
    cleanup();
}

void NetworkMonitor::connectToHost(const QString &ip, int port, ConnectionType type)
{
    if (m_isConnected) {
        disconnectFromHost();
    }
    
    m_currentIp = ip;
    m_currentPort = port;
    m_connectionType = type;
    
    switch (type) {
        case TCP_CONNECTION:
            m_tcpSocket->connectToHost(ip, port);
            break;
            
        case UDP_CONNECTION:
            if (m_udpSocket->bind()) {
                m_isConnected = true;
                emit connectionStatusChanged(true);
                m_connectionTimer->start();
            } else {
                emit errorOccurred("UDP绑定失败");
            }
            break;
            
        case HTTP_CONNECTION:
            m_baseUrl = QString("http://%1:%2").arg(ip).arg(port);
            // Test HTTP connection by sending a simple GET request
            sendHttpRequest("/");
            break;
    }
}

void NetworkMonitor::disconnectFromHost()
{
    cleanup();
    
    if (m_isConnected) {
        m_isConnected = false;
        emit connectionStatusChanged(false);
    }
}

void NetworkMonitor::sendData(const QString &data)
{
    if (!m_isConnected) {
        emit errorOccurred("未建立连接");
        return;
    }
    
    QByteArray dataBytes = data.toUtf8();
    
    switch (m_connectionType) {
        case TCP_CONNECTION:
            if (m_tcpSocket->state() == QTcpSocket::ConnectedState) {
                m_tcpSocket->write(dataBytes + "\n");
                m_tcpSocket->flush();
            } else {
                emit errorOccurred("TCP连接未建立");
            }
            break;
            
        case UDP_CONNECTION:
            {
                qint64 bytesWritten = m_udpSocket->writeDatagram(dataBytes, QHostAddress(m_currentIp), m_currentPort);
                if (bytesWritten == -1) {
                    emit errorOccurred("UDP发送失败");
                }
            }
            break;
            
        case HTTP_CONNECTION:
            // For HTTP, treat data as endpoint path
            sendHttpRequest(data.startsWith("/") ? data : "/" + data);
            break;
    }
}

void NetworkMonitor::sendHttpRequest(const QString &endpoint)
{
    if (m_connectionType != HTTP_CONNECTION) {
        emit errorOccurred("当前不是HTTP连接模式");
        return;
    }
    
    QString url = m_baseUrl + endpoint;
    QNetworkRequest request;
    request.setUrl(QUrl(url));
    request.setRawHeader("User-Agent", "Monitor System 1.0");
    request.setRawHeader("Content-Type", "application/json");
    
    QNetworkReply *reply = m_networkManager->get(request);
    
    // Set timeout
    QTimer::singleShot(10000, reply, [reply]() {
        if (reply->isRunning()) {
            reply->abort();
        }
    });
}

bool NetworkMonitor::isConnected() const
{
    return m_isConnected;
}

QString NetworkMonitor::getConnectionInfo() const
{
    QString typeStr;
    switch (m_connectionType) {
        case TCP_CONNECTION:
            typeStr = "TCP";
            break;
        case UDP_CONNECTION:
            typeStr = "UDP";
            break;
        case HTTP_CONNECTION:
            typeStr = "HTTP";
            break;
    }
    
    return QString("%1://%2:%3").arg(typeStr).arg(m_currentIp).arg(m_currentPort);
}

void NetworkMonitor::onTcpConnected()
{
    m_isConnected = true;
    emit connectionStatusChanged(true);
    m_connectionTimer->start();
}

void NetworkMonitor::onTcpDisconnected()
{
    m_isConnected = false;
    m_connectionTimer->stop();
    emit connectionStatusChanged(false);
}

void NetworkMonitor::onTcpError(QAbstractSocket::SocketError error)
{
    QString errorMsg = formatError(error);
    emit errorOccurred(QString("TCP错误: %1").arg(errorMsg));
    
    if (m_isConnected) {
        m_isConnected = false;
        emit connectionStatusChanged(false);
    }
}

void NetworkMonitor::onTcpReadyRead()
{
    while (m_tcpSocket->canReadLine()) {
        QByteArray data = m_tcpSocket->readLine();
        QString message = QString::fromUtf8(data).trimmed();
        if (!message.isEmpty()) {
            emit dataReceived(message);
        }
    }
}

void NetworkMonitor::onUdpReadyRead()
{
    while (m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(m_udpSocket->pendingDatagramSize());
        QHostAddress sender;
        quint16 senderPort;
        
        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &sender, &senderPort);
        
        QString message = QString::fromUtf8(datagram);
        emit dataReceived(QString("从 %1:%2 - %3").arg(sender.toString()).arg(senderPort).arg(message));
    }
}

void NetworkMonitor::onUdpError(QAbstractSocket::SocketError error)
{
    QString errorMsg = formatError(error);
    emit errorOccurred(QString("UDP错误: %1").arg(errorMsg));
}

void NetworkMonitor::onHttpFinished(QNetworkReply *reply)
{
    reply->deleteLater();
    
    if (reply->error() == QNetworkReply::NoError) {
        if (!m_isConnected && m_connectionType == HTTP_CONNECTION) {
            m_isConnected = true;
            emit connectionStatusChanged(true);
            m_connectionTimer->start();
        }
        
        QByteArray data = reply->readAll();
        QString response = QString::fromUtf8(data);
        
        // Limit response size for display
        if (response.length() > 1000) {
            response = response.left(1000) + "... (截断)";
        }
        
        emit dataReceived(QString("HTTP响应 [%1]: %2")
                         .arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt())
                         .arg(response));
    } else {
        if (m_connectionType == HTTP_CONNECTION && reply->url().path() == "/") {
            // Initial connection test failed
            emit errorOccurred(QString("HTTP连接失败: %1").arg(reply->errorString()));
        } else {
            emit errorOccurred(QString("HTTP请求失败: %1").arg(reply->errorString()));
        }
    }
}

void NetworkMonitor::checkConnection()
{
    switch (m_connectionType) {
        case TCP_CONNECTION:
            if (m_tcpSocket->state() != QTcpSocket::ConnectedState) {
                if (m_isConnected) {
                    m_isConnected = false;
                    emit connectionStatusChanged(false);
                }
            }
            break;
            
        case UDP_CONNECTION:
            // UDP is connectionless, so we assume it's always connected if bound
            if (m_udpSocket->state() != QUdpSocket::BoundState) {
                if (m_isConnected) {
                    m_isConnected = false;
                    emit connectionStatusChanged(false);
                }
            }
            break;
            
        case HTTP_CONNECTION:
            // Periodically test HTTP connection
            sendHttpRequest("/");
            break;
    }
}

void NetworkMonitor::cleanup()
{
    m_connectionTimer->stop();
    
    if (m_tcpSocket->state() != QTcpSocket::UnconnectedState) {
        m_tcpSocket->disconnectFromHost();
        if (m_tcpSocket->state() != QTcpSocket::UnconnectedState) {
            m_tcpSocket->waitForDisconnected(3000);
        }
    }
    
    if (m_udpSocket->state() == QUdpSocket::BoundState) {
        m_udpSocket->close();
    }
    
    m_isConnected = false;
}

QString NetworkMonitor::formatError(QAbstractSocket::SocketError error)
{
    switch (error) {
        case QAbstractSocket::ConnectionRefusedError:
            return "连接被拒绝";
        case QAbstractSocket::RemoteHostClosedError:
            return "远程主机关闭连接";
        case QAbstractSocket::HostNotFoundError:
            return "找不到主机";
        case QAbstractSocket::SocketAccessError:
            return "套接字访问错误";
        case QAbstractSocket::NetworkError:
            return "网络错误";
        case QAbstractSocket::SocketTimeoutError:
            return "连接超时";
        default:
            return QString("未知错误 (%1)").arg(static_cast<int>(error));
    }
}
