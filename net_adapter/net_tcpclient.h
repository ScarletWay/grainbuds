/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_tcpclient.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_TCPCLIENT_H
#define NET_TCPCLIENT_H

#include <QTcpSocket>
#include "stable.h"

namespace Speedpro { namespace Venus { namespace GrainBuds {

class net_TcpClient :public QObject
{
    Q_OBJECT

public:
    net_TcpClient();
    ~net_TcpClient();
    void write(const QByteArray &);
    bool connectToServer();
    bool isConnected() { return _isConnected; }

signals:
    void recvData(QByteArray);
    void connectStatus(bool);
public slots:
//    void execute(const net_parameter &);
    void initObject();
    void init();

private slots:
    void readyRead();
    void connected();
    void stateChanged(QAbstractSocket::SocketState);
private :
    QTcpSocket * _socket = nullptr;
    bool         _isConnected = false;
    QTimer *     _reConnTimer;
};

} } }
#endif // NET_TCPCLIENT_H
