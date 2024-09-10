/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (imoveable.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef IMOVEABLE_H
#define IMOVEABLE_H
#include "qobject.h"

namespace Speedpro { namespace Venus { namespace Adapter {

class IMoveable : public QObject
{
    Q_OBJECT

public:
    IMoveable(QObject * parent = 0);
    virtual ~IMoveable() {}

public slots:
    virtual void initObject() = 0;

};

} } }
#endif // IMOVEABLE_H
