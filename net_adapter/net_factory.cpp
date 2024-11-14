/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_factory.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_factory.h"

using namespace  Speedpro::Venus::Adapter;

net_Factory::net_Factory(QObject * parent) : QObject(parent)
{
    _obj = parent;
}

net_Factory::~net_Factory()
{
}

net_adapter * net_Factory::makeNetAdapterInstance(NET_ADAPTER_TYPE code_)
{
    switch (code_) {
    case NET_ADAPTER_TYPE::FTPUPLOADER:
        _currentAdapter = new net_FtpUploader();
        break;
    case NET_ADAPTER_TYPE::MODBUS:
        _currentAdapter = new net_Modbus(PLC_TYPE::PACK);
        break;
    case NET_ADAPTER_TYPE::UDP:
        _currentAdapter = new net_udp();
        break;
    case NET_ADAPTER_TYPE::HTTP:
        _currentAdapter = new net_http();
        break;
    case NET_ADAPTER_TYPE::TCP_CLIENT:
        _currentAdapter = new net_TcpClient();
        break;
    default:
        break;
    }
    return _currentAdapter;
}
