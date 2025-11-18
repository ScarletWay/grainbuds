/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_tcpclient.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_tcpclient.h"

using namespace Speedpro::Venus::Adapter;
net_TcpClient::net_TcpClient()
{
    qRegisterMetaType<QAbstractSocket::SocketState>("QAbstractSocket::SocketState");
}

net_TcpClient::~net_TcpClient()
{
    if(_reConnTimer)
    {
        disconnect(_reConnTimer, &QTimer::timeout, this, &net_TcpClient::connectToServer);
        delete _reConnTimer;
        _reConnTimer = nullptr;
    }

    if(_socket)
    {
//        disconnect(_socket, &QTcpSocket::readyRead, this, &net_TcpClient::readyRead);
//        disconnect(_socket, &QTcpSocket::stateChanged, this, &net_TcpClient::stateChanged);
        delete _socket;
        _socket = nullptr;
    }
}

void net_TcpClient::execute(const net_parameter & p_)
{
    switch (p_.action())
    {
    case NET_ACTIONS::READ_ELECT_METER:
    {
        if (_socket == nullptr)
            break;
        QByteArray data;
        p_.getValue(NET_PARAS::TCP_DATA, data);
        write(data);
        break;
    }
    case NET_ACTIONS::RECONNECT_TCP:
    {
        _reConnTimer->start();
        break;
    }
    default:
        break;
    }
}

void net_TcpClient::write(const QByteArray & data_)
{
    if (_socket != nullptr)
    {
        if(_socket->write(data_) > 0)
            SP_LOG_DEBUG(tr("tcp Send data: ") + data_.toHex());
    }
    else
        SP_LOG_ERROR(tr("tcp Send fail"));
}

void net_TcpClient::init()
{

}

void net_TcpClient::init(const net_parameter &)
{

}

void net_TcpClient::initObject()
{
    _reConnTimer = new QTimer();
    _reConnTimer->setInterval(500);
    connect(_reConnTimer, &QTimer::timeout, this, &net_TcpClient::connectToServer);
    _socket = new QTcpSocket();
    //    _socket->setSocketOption(QAbstractSocket::KeepAliveOption,1);
    _socket->setSocketOption(QAbstractSocket::LowDelayOption,1);//立即发送ｔｃｐ消息，不要等待
//    connect(_socket, &QTcpSocket::readyRead, this, &net_TcpClient::readyRead);
//    connect(_socket, &QTcpSocket::stateChanged, this, &net_TcpClient::stateChanged);
}

void net_TcpClient::stateChanged(QAbstractSocket::SocketState state_)
{
    switch (state_) {
    case QAbstractSocket::SocketState::UnconnectedState:
    case QAbstractSocket::SocketState::ClosingState:
        if(_isConnected)
        {
            _isConnected = false;
            emit connectState(_isConnected);
            SP_LOG_INFO(QString("net disconnect from %1 tcp server").arg(_totalElec?"total":"elec"));
        }
        break;
    case QAbstractSocket::SocketState::ConnectedState:
        _isConnected = true;
        emit connectState(_isConnected);
        SP_LOG_INFO(QString("connect to %1 tcp server success").arg(_totalElec?"total":"elec"));
        break;
    case QAbstractSocket::SocketState::ConnectingState:
                SP_LOG_INFO(QString("connecting to %1 tcp server %2").arg(_totalElec?"total":"elec").arg(SP_GRAINBUDS_ELEC_METER_SERVER));
        break;
    default:
        break;
    }
}

bool net_TcpClient::connectToServer()
{
    if(_isConnected)
    {
        SP_LOG_DEBUG("abort");
        _socket->abort();
    }

    _socket->connectToHost(SP_GRAINBUDS_ELEC_METER_SERVER, SP_GRAINBUDS_ELEC_METER_PORT);
    _isConnected = _socket->waitForConnected(500);
    if(_isConnected)
    {
        _reConnTimer->stop();
    }
    return true;
}

void net_TcpClient::readyRead()
{
    QByteArray data_ = _socket->readAll();
    SP_LOG_DEBUG("tcp RECV: " + data_.toHex());
    net_result res;
    res.setValue(NET_RESULTS::NET_RES_TCP_DATA, data_);
    emit result(res);
}


