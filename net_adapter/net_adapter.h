/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_adapter.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_ADAPTER_H
#define NET_ADAPTER_H

#include "imoveable.h"
#include "net_adapter/net_result.h"
#include "net_adapter/net_parameter.h"

namespace Speedpro { namespace Venus { namespace Adapter {

class net_adapter: public IMoveable, public iAdapter<net_result, const net_parameter &>
{
    Q_OBJECT

public:
    explicit net_adapter();
    virtual ~net_adapter();

    virtual net_result output(const net_parameter &){ return net_result();}

public slots:
    virtual void execute(const net_parameter &) = 0;
    virtual void initObject() = 0;

protected:
    virtual void init(const net_parameter &) = 0;

signals:
    void result(const net_result &);
    void connectState(bool);
};

} } }
#endif // NET_ADAPTER_H
