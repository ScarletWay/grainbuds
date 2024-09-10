/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_tcpclient.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_tcpclient.h"

using namespace Speedpro::Venus::GrainBuds;
net_TcpClient::net_TcpClient()
{
    qRegisterMetaType<QAbstractSocket::SocketState>("QAbstractSocket::SocketState");
}

net_TcpClient::~net_TcpClient()
{
    if(_socket)
    {
        delete _socket;
        _socket = nullptr;
    }
}

//void net_TcpClient::execute(const net_parameter & p_)
//{
//    switch (p_.action())
//    {
//    case NET_ACTIONS::NET_WRITE_DATA:
//    {
//        if (_socket == nullptr) break;
//        QByteArray data;
//        p_.getValue(NET_PARAS::NET_DATA, data);
//        write(data);
//        break;
//    }
//    case NET_ACTIONS::SET_PACKET_LEN:
//    {
//        int len;
//        p_.getValue(NET_PARAS::SET_DATA, len);
//        _fixDataLen = len;
//        break;
//    }
//    case NET_ACTIONS::RECONNECT:
//    {
//        _socket->disconnect();
//        _isConnected = true;
//        connectToServer();
//        break;
//    }
//    default:
//        break;
//    }
//}

void net_TcpClient::write(const QByteArray & data_)
{
    if (_socket != nullptr)
    {
        if(_socket->write(data_) > 0)
            SP_LOG_DEBUG(tr("Send data: ") + data_.toHex());
    }
    else
       SP_LOG_ERROR(tr("tcp Send fail"));
}

void net_TcpClient::init()
{

}

void net_TcpClient::initObject()
{
    _reConnTimer = new QTimer();
    _reConnTimer->setInterval(500);
    connect(_reConnTimer, &QTimer::timeout, this, &net_TcpClient::connectToServer);
    _socket = new QTcpSocket();
    _socket->setSocketOption(QAbstractSocket::KeepAliveOption,1);
    connect(_socket, &QTcpSocket::readyRead, this, &net_TcpClient::readyRead);
    connect(_socket, &QTcpSocket::connected, this, &net_TcpClient::connected);
    connect(_socket, &QTcpSocket::stateChanged, this, &net_TcpClient::stateChanged);
    QThread::sleep(5);
    connectToServer();
}

void net_TcpClient::connected()
{
    _isConnected = true;
    emit connectStatus(_isConnected);
    SP_LOG_INFO("connect to plc success");
}

void net_TcpClient::stateChanged(QAbstractSocket::SocketState state_)
{
    switch (state_) {
    case QAbstractSocket::SocketState::UnconnectedState:
    {
        _isConnected = false;
        _reConnTimer->start();
        emit connectStatus(_isConnected);
        SP_LOG_ERROR("net disconnect from plc");
        break;
    }
    default:
        break;
    }
}

bool net_TcpClient::connectToServer()
{
    _socket->connectToHost(SP_GRAINBUDS_PLC_IP, SP_GRAINBUDS_PLC_PORT);
    _isConnected = _socket->waitForConnected(1000);
    if(_isConnected)
    {
        _reConnTimer->stop();
    }
    else
        _reConnTimer->start();
    return true;
}

void net_TcpClient::readyRead()
{
    QByteArray data_ = _socket->readAll();   
    SP_LOG_DEBUG("RECV: " + data_.toHex());
    emit recvData(data_);
}


