/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (iparameter) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef IPARAMETER_H
#define IPARAMETER_H

#include <net_adapter/iadapter.h>

namespace Speedpro { namespace Venus { namespace Adapter {

template<class A, class I>
class iParameter
{
public:
    iParameter(A action_, int caller_key_ = CALLER::ANONYMOUS) { _action = action_; _caller_key = caller_key_; }
    virtual ~iParameter() { }

    A action() const { return _action; }
    void setAction(A a_) { _action = a_; }

    int callerKey() const { return _caller_key; }
    void setCallerKey(int k_) { _caller_key = k_; }
    I param() const { return _param; }
    void setParam(I i_) { _param = i_; }

protected:
    A _action;
    I _param;
    int _caller_key = CALLER::ANONYMOUS;
};

} } }

#endif // IPARAMETER_H
