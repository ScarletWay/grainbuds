/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_result.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "net_result.h"

using namespace Speedpro::Venus::Adapter;

net_result::net_result():net_result(0) { }

net_result::net_result(int k_) : iResult<NET_RESULTS>(k_) {
}

net_result::~net_result()
{

}

void net_result::getValue(NET_RESULTS _i, PackStatInfo & r_) const
{  
    if (hasContent(_i, NET_RESULTS::NET_RES_DEV_STATUS))
    {
        r_ = _statRes;
    }
}

void net_result::setValue(NET_RESULTS _i, PackStatInfo r_)
{   
    addContent(_i);
    _statRes = r_;
}


void net_result::getValue(NET_RESULTS _i, uint16_t & r_) const
{
    if (hasContent(_i, NET_RESULTS::NET_RES_FRONT_CMD) || hasContent(_i, NET_RESULTS::NET_RES_DEV_ADDR))
    {
        r_ = _uint16Res;
    }
}

void net_result::setValue(NET_RESULTS _i, uint16_t v_)
{
    addContent(_i);
    _uint16Res = v_;
}

void net_result::getValue(NET_RESULTS _i, uint32_t & r_) const
{
    if (hasContent(_i, NET_RESULTS::NET_RES_FRONT_TRIG) || hasContent(_i, NET_RESULTS::NET_RES_READ_TIMEOUT) || hasContent(_i, NET_RESULTS::NET_RES_WRITE_TIMEOUT))
    {
        r_ = _uint32Res;
    }
}

void net_result::setValue(NET_RESULTS _i, uint32_t v_)
{
    addContent(_i);
    _uint32Res = v_;
}

void net_result::getValue(NET_RESULTS _i, QString & r_) const
{
    if(hasContent(_i, NET_RESULTS::NET_RES_DEV_SN))
    {
        r_ = _strRes;
    }
}

void net_result::setValue(NET_RESULTS _i, QString v_)
{
    addContent(_i);
    _strRes = v_;
}

void net_result::getValue(NET_RESULTS _i, QMap<PLC_TYPE,QString> & r_) const
{
    if(hasContent(_i, NET_RESULTS::NET_RES_DEV_IP))
    {
        r_ = _ipRes;
    }
}

void net_result::setValue(NET_RESULTS _i, QMap<PLC_TYPE,QString> v_)
{
    addContent(_i);
    _ipRes = v_;
}

void net_result::getValue(NET_RESULTS _i, QMap<PLC_TYPE,int> & r_) const
{
    if(hasContent(_i, NET_RESULTS::NET_RES_FIRM_VER))
    {
        r_ = _verRes;
    }
}

void net_result::setValue(NET_RESULTS _i, QMap<PLC_TYPE,int> v_)
{
    addContent(_i);
    _verRes = v_;
}

void net_result::getValue(NET_RESULTS _i, PLC_TYPE & r_) const
{
    if (hasContent(_i, NET_RESULTS::NET_RES_DEV_TYPE))
    {
        r_ = _typeRes;
    }
}

void net_result::setValue(NET_RESULTS _i, PLC_TYPE v_)
{
    addContent(_i);
    _typeRes = v_;
}

void net_result::getValue(NET_RESULTS _i, SaveImgResult & r_ ) const
{
    if (hasContent(_i, NET_RESULTS::NET_RES_SAVE_IMG))
    {
        r_ = _uploadRes;
    }
}

void net_result::setValue(NET_RESULTS _i, SaveImgResult v_)
{
    addContent(_i);
    _uploadRes = v_;
}

void net_result::getValue(NET_RESULTS _i, QByteArray & r_) const
{
    if (hasContent(_i, NET_RESULTS::NET_RES_READ_FEED_MSG)  || hasContent(_i, NET_RESULTS::NET_RES_READ_BOW_MSG) || hasContent(_i, NET_RESULTS::NET_RES_TCP_DATA))
    {
        r_ = _arrRes;
    }
}

void net_result::setValue(NET_RESULTS _i, QByteArray v_)
{
    addContent(_i);
    _arrRes = v_;
}

