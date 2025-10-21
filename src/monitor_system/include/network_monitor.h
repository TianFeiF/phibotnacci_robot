#ifndef NETWORK_MONITOR_H
#define NETWORK_MONITOR_H

#include <QtCore/QObject>
#include <QtNetwork/QTcpSocket>
#include <QtNetwork/QUdpSocket>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QtCore/QTimer>
#include <QtCore/QString>

class NetworkMonitor : public QObject
{
    Q_OBJECT

public:
    explicit NetworkMonitor(QObject *parent = nullptr);
    ~NetworkMonitor();
    
    enum ConnectionType {
        TCP_CONNECTION,
        UDP_CONNECTION,
        HTTP_CONNECTION
    };

public slots:
    void connectToHost(const QString &ip, int port, ConnectionType type = TCP_CONNECTION);
    void disconnectFromHost();
    void sendData(const QString &data);
    void sendHttpRequest(const QString &endpoint = "");
    
    bool isConnected() const;
    QString getConnectionInfo() const;

signals:
    void connectionStatusChanged(bool connected);
    void dataReceived(const QString &data);
    void errorOccurred(const QString &error);

private slots:
    void onTcpConnected();
    void onTcpDisconnected();
    void onTcpError(QAbstractSocket::SocketError error);
    void onTcpReadyRead();
    
    void onUdpReadyRead();
    void onUdpError(QAbstractSocket::SocketError error);
    
    void onHttpFinished(QNetworkReply *reply);
    
    void checkConnection();

private:
    void cleanup();
    QString formatError(QAbstractSocket::SocketError error);

    // Network components
    QTcpSocket *m_tcpSocket;
    QUdpSocket *m_udpSocket;
    QNetworkAccessManager *m_networkManager;
    
    // Connection info
    QString m_currentIp;
    int m_currentPort;
    ConnectionType m_connectionType;
    bool m_isConnected;
    
    // Monitoring timer
    QTimer *m_connectionTimer;
    
    // HTTP base URL
    QString m_baseUrl;
};

#endif // NETWORK_MONITOR_H
