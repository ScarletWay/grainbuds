/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_parameter.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_PARAMETER_H
#define NET_PARAMETER_H

#include <stable.h>
#include <net_adapter/iresult.h>
#include <iparameter.h>

namespace Speedpro { namespace Venus { namespace Adapter {

enum NET_ACTIONS
{
    _DEFAULT_NET_ACTIONS = 0,
    RESET_COUNT,
    SAVE_IMAGE,
    RESEARCH_IP,
    PLC_FINDED,
    PLC_CONNECTED,

    GET_DEV_STATUS,
    GET_DEV_SN,
    GET_DEV_TYPE,
    GET_DEV_NAME,
    GET_DEV_IP,
    GET_DEV_MASK,
    GET_DEV_GATEWAY,
    GET_DEV_MAC,
    GET_HWD_VER,
    GET_FIRM_VER,
    GET_APP_VER,
    DOWN_CTL,
    DOWN_SIZE,
    DOWN_OFFSET,
    PACK_SIZE,
    FORNT_RESULT,
    FRONT_STATUS,
    FRONT_ALARM,
    READ_FRONT_CMD,
    WRITE_FRONT_CMD,
    FRONT_TRIG,
    BACK_RESULT,
    BACK_STATUS,
    BACK_CMD,
    BACK_TRIG,
    NEW_TRAN_VER,
    NEW_PACK_VER,
    NEW_PRESS_VER,
    NEW_STRAP_VER,
    READ_FEED_MSG,
    READ_BOW_MSG,
    CLEAR_BOW_MSG,
    OPEN_AM_LIGHT,
    CLOSE_AM_LIGHT,
    OPEN_AC_LIGHT,
    CLOSE_AC_LIGHT,
    SET_EXP_MODE_STAT,
    RESET_FINISH,
    RECONNECT_TCP,
    WRITE_BLINDGRAB_PARAM,
    READ_BLINDGRAB_READY,
    READ_BLINDGRAB_PARAM,
};

enum NET_PARAS
{
    IMAGEINFO_DATA = 1,
    ALGO_RESULT,
    RESET_RESULT,
    VER_MSG,
    STATUS_MSG,
    ALARM_MSG,
    SLAVE_TYPE,
    SLAVE_ADDR,
    EXP_MODE_STAT,
    TCP_DATA,
    BLINDGRAB_DATA
};


enum RESET_TYPE
{
    RESET_CAMERA,
    RESET_TRIG,
};

enum REG_ADDR
{
    STATUS_REG = 0x18,
    DEV_SN_REG = 0x9C40,
    DEV_TYPE_REG = 0x9C50,
    DEV_NAME_REG = 0x9C51,
    DEV_IP_REG = 0x9C70,
    DEV_MASK_REG = 0x9C72,
    DEV_GATEWAY_REG = 0x9C74,
    DEV_MAC_REG = 0x9C76,
    DEV_HWD_REG = 0x9C7C,
    DEV_FIRM_REG = 0x9C7D,
    DEV_APP_REG = 0x9C7F,
    DOWN_CTL_REG = 0xEA60,
    DOWN_SIZE_REG = 0xEA61,
    DOWN_OFFSET_REG = 0xEA62,
    PACK_SIZE_REG = 0xEA64,
    FRONT_RESULT_REG = 68,//0x1c,//0x4028,
    FRONT_STATUS_REG = 1073,//67,
    FRONT_ALARM_REG = 1080,//67,
    FRONT_CMD_REG = 67,//69,//0x19,//0x402C,
    FRONT_TRIG_REG = 0x402D,//0x1a,//0x402D,
    BACK_RESULT_REG = 0x4030,
    BACK_STATUS_REG = 0x4033,
    BACK_CMD_REG = 0x4034,
    BACK_TRIG_REG = 0x4035,
    NEW_TRAN_REG = 0x40D4,
    NEW_PACK_REG= 0x40DA,
    NEW_PRESS_REG= 0x40E0,
    NEW_STRAP_REG= 0x40E6,
    FEED_MSG_REG = 0x4010,
    BOW_MSG_REG = 70,
    AM_LIGHT_REG = 996,
    AC_LIGHT_REG = 995,
    EXP_MODE_STAT_REG = 1077,
    RESET_REG = 1076,
    BLINDGRAB_PARAM_REG = 0x4000,
    BLINDGRAB_READY_REG = 0x4100,
};

class net_parameter: public iParameter<NET_ACTIONS, NET_PARAS>
{
public:
    net_parameter();
    explicit net_parameter(NET_ACTIONS, int caller_key_ = CALLER::ANONYMOUS);
    ~net_parameter();

    void getValue(NET_PARAS, ImageInfo &) const;

    void setValue(NET_PARAS, ImageInfo);

    void getValue(NET_PARAS, int &) const;

    void setValue(NET_PARAS, int);

    void getValue(NET_PARAS, RESET_TYPE &) const;

    void setValue(NET_PARAS, RESET_TYPE);

    void getValue(NET_PARAS, PLC_TYPE &) const;

    void setValue(NET_PARAS, PLC_TYPE);

    void getValue(NET_PARAS, QByteArray &) const;

    void setValue(NET_PARAS, QByteArray);


    void getValue(NET_PARAS i_, uint16_t & m_) const;

    void setValue(NET_PARAS i_, uint16_t v_);

private:
    ImageInfo      _img;
    int _algoResult;
    RESET_TYPE  _resetRes;
    QByteArray _arryRes;
    PLC_TYPE _slaveType;
    uint16_t _slaveAddr;
};

} } }

#endif // NET_PARAMETER_H
