/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (threadableobject.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "threadableobject.h"

using namespace Speedpro::Venus::Adapter;
ThreadableObject::ThreadableObject() : _workerThread(new QThread) { }
ThreadableObject::ThreadableObject(IMoveable * obj_) : ThreadableObject()
{
    setThreadObj(obj_);
}

ThreadableObject::~ThreadableObject()
{
    if (_workerThread != nullptr && !_workerThread->isFinished())
    {
        _workerThread->terminate();
        _workerThread->wait();
    }
    SP_LOG_DEBUG("Destory ThreadableObject");
    delete _workerThread;
    _workerThread = nullptr;
}

void ThreadableObject::setThreadObj(IMoveable * obj_)
{
    if (_obj) {
        disconnect(_workerThread, &QThread::finished, _obj, &QObject::deleteLater);
        _obj->deleteLater();
    }
    _obj = obj_;
    _obj->moveToThread(_workerThread);
    connect(_workerThread, &QThread::finished, _obj, &QObject::deleteLater);
}

void ThreadableObject::start()
{
    start(QThread::Priority::NormalPriority);
}

void ThreadableObject::start(QThread::Priority p_)
{
    _workerThread->start(p_);
}

void ThreadableObject::stop()
{
    if (!_workerThread->isFinished())
    {
        _workerThread->terminate();
        _workerThread->wait();
        SP_LOG_DEBUG("ThreadableObject::Stop");
    }
}
