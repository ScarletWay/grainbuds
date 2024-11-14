/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_factory.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_FACTORY_H
#define NET_FACTORY_H

#include "net_ftpuploader.h"
#include "net_modbus.h"
#include "net_udp.h"
#include "net_adapter/net_tcpclient.h"
#include "net_adapter/net_http.h"

namespace Speedpro { namespace Venus { namespace Adapter {

enum NET_ADAPTER_TYPE
{
    NET_ADAPTER_DEFAULT = 0,
    FTPUPLOADER = 1,
    MODBUS = 2,
    UDP = 3,
    HTTP = 4,
    TCP_CLIENT
};

class net_Factory : public QObject
{
    INITIATE_LOG4QT(net_Factory)
    Q_OBJECT

public:
    explicit net_Factory(QObject * parent = 0);
    ~net_Factory();
    net_adapter * makeNetAdapterInstance(NET_ADAPTER_TYPE an);

private:
    net_adapter * _currentAdapter = nullptr;
    QObject * _obj = nullptr;
};

} } }
#endif // NET_FACTORY_H
