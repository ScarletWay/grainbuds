/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_module.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_module.h"
#include "net_modbus.h"

using namespace Speedpro::Venus::Adapter;

net_module::net_module(NET_ADAPTER_TYPE t_, QThread::Priority p_) : ThreadableObject()
{
    net_Factory fac;
    _net = fac.makeNetAdapterInstance(t_);

    if (_net != nullptr)
    {
        setThreadObj(_net);
        connect(_workerThread, &QThread::started, _net, &net_adapter::initObject);
        connect(this, &net_module::execNet, _net, &net_adapter::execute);
        connect(_net, &net_adapter::result, this, &net_module::result);
        connect(_net, &net_adapter::connectState, this, &net_module::connectState);
        start(p_);
    }
    else
    {
        SP_LOG_ERROR("no such net adapter:" + QString::number(t_));
    }
}

net_module::net_module(NET_ADAPTER_TYPE t_, const QString &ip, int port, QThread::Priority p_) : ThreadableObject()
{
    net_Factory fac;
    _net = fac.makeNetAdapterInstance(t_);

    if (_net != nullptr)
    {
        // Set custom IP/port before thread starts
        net_Modbus *modbus = qobject_cast<net_Modbus *>(_net);
        if (modbus)
            modbus->setConnectionInfo(ip, port);

        setThreadObj(_net);
        connect(_workerThread, &QThread::started, _net, &net_adapter::initObject);
        connect(this, &net_module::execNet, _net, &net_adapter::execute);
        connect(_net, &net_adapter::result, this, &net_module::result);
        connect(_net, &net_adapter::connectState, this, &net_module::connectState);
        start(p_);
    }
    else
    {
        SP_LOG_ERROR("no such net adapter:" + QString::number(t_));
    }
}

net_module::~net_module()
{
    if (_net != nullptr) delete _net;
}

void net_module::setLabel(const QString &label)
{
    net_Modbus *modbus = qobject_cast<net_Modbus *>(_net);
    if (modbus)
        modbus->setLabel(label);
}

void net_module::setSlaveAddress(uint16_t addr)
{
    net_Modbus *modbus = qobject_cast<net_Modbus *>(_net);
    if (modbus)
        modbus->setSlaveAddress(addr);
}

void net_module::execute(const net_parameter & p_)
{
    emit execNet(p_);
}
