/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (threadableobject.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef THREADABLEOBJECT_H
#define THREADABLEOBJECT_H

#include "stable.h"
#include "ithreadable.h"
#include "imoveable.h"

namespace Speedpro { namespace Venus { namespace Adapter {

class ThreadableObject : public QObject, public IThreadable
{
    INITIATE_LOG4QT(ThreadableObject)
    Q_OBJECT

public:
    ThreadableObject();
    ThreadableObject(IMoveable *);
    ~ThreadableObject();

    virtual void start();
    virtual void start(QThread::Priority);
    virtual void stop();

protected:
    void setThreadObj(IMoveable *);
    QObject * _obj = nullptr;
    QThread * _workerThread = nullptr;
};

} } }

#endif // THREADABLEOBJECT_H
