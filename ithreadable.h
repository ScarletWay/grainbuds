/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (ithreadable.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef ITHREADABLE_H
#define ITHREADABLE_H

#include "stable.h"

namespace Speedpro { namespace Venus { namespace Adapter {

class IThreadable
{
public:
    IThreadable() {}
    virtual ~IThreadable() {}
    virtual void start() = 0;
    virtual void start(QThread::Priority) = 0;
    virtual void stop() = 0;
};

} } }

#endif // ITHREADABLE_H
