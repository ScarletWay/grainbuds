/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (net_result.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef NET_RESULT_H
#define NET_RESULT_H

#include <stable.h>
#include <net_adapter/iresult.h>

namespace Speedpro { namespace Venus { namespace Adapter {

enum NET_RESULTS
{
    NET_RES_DEV_STATUS = 1,
    NET_RES_DEV_SN = 2,
    NET_RES_DEV_TYPE = 4,
    NET_RES_DEV_ADDR = 8,
    NET_RES_DEV_IP = 0x10,
    NET_RES_DEV_MASK = 0x20,
    NET_RES_DEV_GATEWAY = 0x40,
    NET_RES_DEV_MAC = 0x80,
    NET_RES_HWD_VER = 0x100,
    NET_RES_FIRM_VER = 0x200,
    NET_RES_APP_VER = 0x400,
    NET_RES_READ_BOW_MSG = 0x800,
    NET_RES_CLEAR_BOW_MSG = 0x1000,
    NET_RES_DOWN_OFFSET = 0x2000,
    NET_RES_PACK_SIZE = 0x4000,
    NET_RES_FORNT_RESULT = 0x8000,
    NET_RES_FRONT_STATUS = 0x10000,
    NET_RES_FRONT_CMD = 0x20000,
    NET_RES_FRONT_TRIG = 0x40000,
    NET_RES_FRONT_ALARM = 0x80000,
    NET_RES_OPEN_AM_LIGHT = 0x100000,
    NET_RES_CLOSE_AM_LIGHT = 0x200000,
    NET_RES_RESET_FINISH = 0x400000 ,

    NET_RES_OPEN_AC_LIGHT = 0x800000,
    NET_RES_CLOSE_AC_LIGHT = 0x1000000,
    NET_RES_NEW_PRESS_VER = 0x2000000,
    NET_RES_NEW_STRAP_VER = 0x4000000,
    NET_RES_READ_TIMEOUT = 0x8000000,
    NET_RES_WRITE_TIMEOUT = 0x10000000,
    NET_RES_SAVE_IMG = 0x20000000,
    NET_RES_READ_FEED_MSG = 0x40000000,
    NET_RES_TCP_DATA = 0x80000000,
};

enum CCD_WORKSTATUS
{
    NORMAL = 1,
    NODEVICE,
    NOMMAP,
    NOTSUPPORTTYPE
};

struct CCD_CONFIG
{
    bool isNull = true;
    int width = 0;
    int height = 0;
    int exposureTime = 0;
    int blackcorner = 0;
    int leveltran = 0;
    int rgb2gray = 0;
    QString gain;
};

class net_result : public iResult<NET_RESULTS>
{
    INITIATE_LOG4QT(net_result)

public:
    net_result();
    net_result(int);
    ~net_result();
    void getValue(NET_RESULTS, PackStatInfo & ) const;
    void setValue(NET_RESULTS, PackStatInfo);

    void getValue(NET_RESULTS, uint16_t &) const;
    void setValue(NET_RESULTS, uint16_t);

    void getValue(NET_RESULTS, uint32_t &) const;
    void setValue(NET_RESULTS, uint32_t);

    void getValue(NET_RESULTS, QString & ) const;
    void setValue(NET_RESULTS, QString);

    void getValue(NET_RESULTS, QMap<PLC_TYPE,QString> &) const;
    void setValue(NET_RESULTS, QMap<PLC_TYPE,QString>);

    void getValue(NET_RESULTS, QMap<PLC_TYPE,int> &) const;
    void setValue(NET_RESULTS, QMap<PLC_TYPE,int>);


    void getValue(NET_RESULTS, PLC_TYPE & ) const;
    void setValue(NET_RESULTS, PLC_TYPE);

    void getValue(NET_RESULTS, SaveImgResult & ) const;
    void setValue(NET_RESULTS, SaveImgResult);

    void getValue(NET_RESULTS, QByteArray &) const;
    void setValue(NET_RESULTS, QByteArray);

private:
    uint32_t                _uint32Res = -1;
    uint16_t                _uint16Res = -1;
    QString                 _strRes;
    PackStatInfo            _statRes;
    PLC_TYPE                _typeRes;
    SaveImgResult           _uploadRes;
    QMap<PLC_TYPE,QString>  _ipRes;
    QMap<PLC_TYPE,int>      _verRes;
    QByteArray              _arrRes;

};

} } }
#endif // NET_RESULT_H
