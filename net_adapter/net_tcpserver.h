/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_tcpserver.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_TCPSERVER_H
#define NET_TCPSERVER_H

#include <QThread>
#include <QTcpServer>
#include <QTcpSocket>
#include <QHostAddress>
#include "stable.h"

namespace Speedpro { namespace Venus { namespace GrainBuds {

class MyTcpSocket : public QTcpSocket
{
    Q_OBJECT
public:
    MyTcpSocket(int socketdesc,QTcpSocket *parent = NULL);
    ~MyTcpSocket();

public slots:
    void sendData(QByteArray);
};

class MyTcpServer : public QTcpServer
{
    Q_OBJECT
public:
    MyTcpServer(const QString &ip, int port, QTcpServer *parent = NULL);
    ~MyTcpServer();
signals:
    void sendData(QByteArray);
    void socketDisConnect();
    void socketConnect();
    void recvData(QByteArray);
protected:
    void incomingConnection(qintptr socketDescriptor);

private slots:
    void SocketDisconn();
    void ReadAndParseData();

private:
    QList<MyTcpSocket*> m_socketList;
    QString m_recvDataStr;
};

class net_TcpServer :public QObject
{
    Q_OBJECT

public:
    net_TcpServer();
    ~net_TcpServer();

signals:
    void socketConnect();
    void SocketDisconn();
    void sendData(QByteArray);
    void recvData(QByteArray);

public slots:
    void init();
    void initObject();

private:
    MyTcpServer * _server;
    QList<MyTcpSocket*> m_socketList;
    QString m_recvDataStr;
    int  _port;
};

} } }
#endif // NET_TCPSERVER_H
