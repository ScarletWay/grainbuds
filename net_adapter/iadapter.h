/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (iadapter.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef IADAPTER_H
#define IADAPTER_H

namespace Speedpro { namespace Venus { namespace Adapter {

enum CALLER
{
    CAMESETTING = 0x1000,  // camera setting view
    MONITOR     = 0x2000,  // dashboard monitor view
    IOTRIGGER   = 0x3000,  // io trigger
    ALGOSETTING = 0x4000,  // algo setting view
    CENTSETTING = 0x4020,  // algo setting view
    PROC_CTL    = 0x5000,  // process controller
    WEBSERVICE  = 0x6000,  // web service
    MSGSERVICE  = 0x7000,  // msg service
    REMOTEMSG   = 0x7010,  // Walls remote message
    WALLSDBG    = 0x7020,  // Walls single debug view
    PLCSERVICE  = 0x8000,  // plc msg service
    BAMBOODBG   = 0x9000,  // Bamboo single debug view   
    DIRECT_EXEC = 0xa000,  // modbus call
    ANONYMOUS   = -999999999
};

template<class T, class P>
class iAdapter
{
public:
    iAdapter() {}
    virtual ~iAdapter() {}
    virtual T output(P) = 0;

public slots:
    virtual void execute(P) = 0;

protected:
    virtual void init(P) = 0;
};

} } }

#endif // IADAPTER_H
