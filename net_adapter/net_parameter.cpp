/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_parameter.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_parameter.h"

using namespace Speedpro::Venus::Adapter;

net_parameter::net_parameter():net_parameter(NET_ACTIONS::_DEFAULT_NET_ACTIONS, 0)
{

}

net_parameter::net_parameter(NET_ACTIONS a, int caller_key_) : iParameter(a, caller_key_)
{

}

net_parameter::~net_parameter()
{

}

void net_parameter::getValue(NET_PARAS i_, ImageInfo & m_) const
{
    if (i_ == NET_PARAS::IMAGEINFO_DATA)
        m_ = _img;
}

void net_parameter::setValue(NET_PARAS i_, ImageInfo v_)
{
    if (i_ == NET_PARAS::IMAGEINFO_DATA)
    {
        setParam(i_);
        _img = v_;
    }
}

void net_parameter::getValue(NET_PARAS i_, int & m_) const
{
    if (i_ == NET_PARAS::ALGO_RESULT)
        m_ = _algoResult;
}

void net_parameter::setValue(NET_PARAS i_, int v_)
{
    if (i_ == NET_PARAS::ALGO_RESULT)
        _algoResult = v_;
}

void net_parameter::getValue(NET_PARAS i_, RESET_TYPE & m_) const
{
    if (i_ == NET_PARAS::RESET_RESULT)
        m_ = _resetRes;
}

void net_parameter::setValue(NET_PARAS i_, RESET_TYPE v_)
{
    if (i_ == NET_PARAS::RESET_RESULT)
        _resetRes = v_;
}

void net_parameter::getValue(NET_PARAS i_, PLC_TYPE & m_) const
{
    if (i_ == NET_PARAS::SLAVE_TYPE)
        m_ = _slaveType;
}

void net_parameter::setValue(NET_PARAS i_, PLC_TYPE v_)
{
    if (i_ == NET_PARAS::SLAVE_TYPE)
        _slaveType = v_;
}

void net_parameter::getValue(NET_PARAS i_, QByteArray & m_) const
{
    if (i_ == NET_PARAS::VER_MSG || i_ == NET_PARAS::STATUS_MSG || i_ == NET_PARAS::ALARM_MSG || i_ == NET_PARAS::EXP_MODE_STAT || i_== NET_PARAS::TCP_DATA || i_ == NET_PARAS::BLINDGRAB_DATA)
        m_ = _arryRes;
}

void net_parameter::setValue(NET_PARAS i_, QByteArray v_)
{
    if (i_ == NET_PARAS::VER_MSG || i_ == NET_PARAS::STATUS_MSG || i_ == NET_PARAS::ALARM_MSG || i_ == NET_PARAS::EXP_MODE_STAT || i_== NET_PARAS::TCP_DATA || i_ == NET_PARAS::BLINDGRAB_DATA)
        _arryRes = v_;
}


void net_parameter::getValue(NET_PARAS i_, uint16_t & m_) const
{
    if (i_ == NET_PARAS::SLAVE_ADDR)
        m_ = _slaveAddr;
}

void net_parameter::setValue(NET_PARAS i_, uint16_t v_)
{
    if (i_ == NET_PARAS::SLAVE_ADDR)
        _slaveAddr = v_;
}
