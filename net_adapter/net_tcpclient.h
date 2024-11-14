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
#include <net_adapter/net_adapter.h>
#include <net_adapter/net_parameter.h>

namespace Speedpro { namespace Venus { namespace Adapter {

class net_TcpClient :public net_adapter
{
    Q_OBJECT

public:
    net_TcpClient();
    ~net_TcpClient();
    void write(const QByteArray &);
    bool connectToServer();
    bool isConnected() { return _isConnected; }
    void setTotalElec(){_totalElec = true;}

public slots:
    void execute(const Speedpro::Venus::Adapter::net_parameter &);
    void initObject();
    void init();
    void init(const net_parameter &);

private slots:
    void readyRead();
    void stateChanged(QAbstractSocket::SocketState);
private :
    QTcpSocket * _socket = nullptr;
    bool         _isConnected = false;
    QTimer *     _reConnTimer;
    bool         _totalElec = false;
};

} } }
#endif // NET_TCPCLIENT_H
