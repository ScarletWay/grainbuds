/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_module.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_MODULE_H
#define NET_MODULE_H

#include "threadableobject.h"
#include "net_factory.h"

namespace Speedpro { namespace Venus { namespace Adapter {

enum MODBUS_TYPE
{
    READ_COIL_STATUS = 0x01,           //读线圈状态
    READ_INPUT_STATUS = 0x02,          //读离散输入状态
    READ_HOLDING_REGISTER = 0x03,      //读保持寄存器
    READ_INPUT_REGISTER = 0x04,        //读输入寄存器
    WRITE_SINGLE_COIL = 0x05,          //写线圈状态
    WRITE_SINGLE_REGISTER = 0x06,      //写单个保持寄存器
    WRITE_MULTIPLE_COIL = 0x0F,        //写多个线圈
    WRITE_MULTIPLE_REGISTER= 0x10      //写多个保持寄存器
};

class net_module : public ThreadableObject
{
    INITIATE_LOG4QT(net_module)
    Q_OBJECT

public:
    explicit net_module(NET_ADAPTER_TYPE, QThread::Priority p = QThread::Priority::TimeCriticalPriority);
    explicit net_module(NET_ADAPTER_TYPE, const QString &ip, int port, QThread::Priority p = QThread::Priority::TimeCriticalPriority);
    ~net_module();

    void setLabel(const QString &label);
    void setSlaveAddress(uint16_t addr);

public slots:
    // caller can connect its signal to this slot
    // or call it directly
    void execute(const net_parameter &);

signals:
    void result(const net_result &);
    // use signal slot to communicate with algo_agent
    // because algo_agent is running at a different thread
    void execNet(const net_parameter &);
    //net state
    void connectState(bool);

private:
    net_adapter * _net = nullptr;

};

} } }
#endif // NET_MODULE_H
