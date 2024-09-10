/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_tcpserver.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_tcpserver.h"


#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

using namespace Speedpro::Venus::GrainBuds;
MyTcpSocket::MyTcpSocket(int sock, QTcpSocket *parent) : QTcpSocket(parent)
{
    this->setSocketDescriptor(sock);
}

MyTcpSocket::~MyTcpSocket()
{

}

void MyTcpSocket::sendData(QByteArray data_ )
{
    qint64 num = write(data_);
    if(num < 0)
    {
        SP_LOG_ERROR("send print data fail");
    }
    else
    {
        SP_LOG_DEBUG("send net data:" + QString(data_.toHex()));
    }
}

MyTcpServer::MyTcpServer(const QString &ip, int port, QTcpServer *parent) : QTcpServer(parent)
{
    bool isSuccess = false;
    if (ip.isEmpty())
    {
        isSuccess = this->listen(QHostAddress::Any, port);
    }
    else
    {
        isSuccess = this->listen(QHostAddress(ip), port);
    }

    if (isSuccess)
    {
        SP_LOG_INFO("Listening on port" + QString::number(port));
    }
    else
    {
        SP_LOG_INFO("Listening on port" + QString::number(port) + "FAILED!!");
    }
    SP_LOG_INFO(QString("Thread object is started: %0 ").arg(this->metaObject()->className()));

}

MyTcpServer::~MyTcpServer()
{
    this->close();
    QList<MyTcpSocket*>::iterator it = m_socketList.begin();
    for (; it != m_socketList.end(); )
    {
        MyTcpSocket* sock = *it;
        m_socketList.erase(it++);
        delete sock;
        sock = NULL;
    }
    m_socketList.clear();
}

void MyTcpServer::ReadAndParseData()
{
    MyTcpSocket *socket = (MyTcpSocket*)sender();
    QByteArray data = socket->readAll();
    SP_LOG_DEBUG("recv:" + data.toHex());
    if(data.length() > 0)
    {
        emit recvData(data);
    }
}

/*
Note: If you want to handle an incoming connection as a new QTcpSocket object in another thread you have to
pass the socketDescriptor to the other thread and create the QTcpSocket object there and use its setSocketDescriptor() method.
*/
void MyTcpServer::incomingConnection(qintptr socketDescriptor)
{
    MyTcpSocket *socket = new MyTcpSocket(socketDescriptor);  
    socket->setSocketOption(QAbstractSocket::LowDelayOption,1);
    socket->setSocketOption(QAbstractSocket::KeepAliveOption,1);
    m_socketList.append(socket);
    connect(socket, &MyTcpSocket::readyRead, this, &MyTcpServer::ReadAndParseData);
    connect(socket, &MyTcpSocket::disconnected, this, &MyTcpServer::SocketDisconn);
    connect(this, &MyTcpServer::sendData, socket, &MyTcpSocket::sendData);
    QThread *thread = new QThread(socket);
    connect(socket, &MyTcpSocket::disconnected, thread, &QThread::quit);
    socket->moveToThread(thread);
    thread->start();
    emit socketConnect();
}

void MyTcpServer::SocketDisconn()
{
    MyTcpSocket* socket = (MyTcpSocket*)sender();
    QList<MyTcpSocket*>::iterator it = m_socketList.begin();
    emit socketDisConnect();
    m_socketList.erase(it);
    delete socket;
    socket = NULL;
}

net_TcpServer::net_TcpServer() :_port(9100)
{
}

net_TcpServer::~net_TcpServer()
{
    disconnect(_server, &MyTcpServer::socketConnect, this, &net_TcpServer::socketConnect);
    disconnect(_server, &MyTcpServer::socketDisConnect, this, &net_TcpServer::SocketDisconn);
    disconnect(this, &net_TcpServer::sendData, _server, &MyTcpServer::sendData);
    delete _server;
}

void net_TcpServer::init()
{
    initObject();
}

void net_TcpServer::initObject()
{
    _server = new MyTcpServer("",_port);
    connect(_server, &MyTcpServer::socketConnect, this, &net_TcpServer::socketConnect);
    connect(_server, &MyTcpServer::socketDisConnect, this, &net_TcpServer::SocketDisconn);
    connect(this, &net_TcpServer::sendData, _server, &MyTcpServer::sendData);
    connect(_server, &MyTcpServer::recvData, this, &net_TcpServer::recvData);
}


