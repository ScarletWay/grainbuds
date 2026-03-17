/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (iresult) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef IRESULT_H
#define IRESULT_H

#include <net_adapter/iadapter.h>
#include "qstring.h"
#include <GxIAPI.h>
#include <QDateTime>
#include <algoresult.h>

namespace Speedpro { namespace Venus { namespace Adapter {

const QMap<int,QString> fn_type_map = {
    { 1,"AM"},
    { 2,"AC"},
    { 3,"BC"},
    { 4,"CRK"}
};


enum PLC_TYPE
{
    TRAN = 1,
    PACK = 2,
    PRESS = 3,
    STRAP = 4,
    BG = 5
};

const QMap<PLC_TYPE,QString> dev_name_map = {
    { TRAN,"TR"},
    { PACK,"PK"},
    { PRESS,"PR"},
    { STRAP,"ST"},
    { BG,"BG"}
};

enum PackStat
{
    RESET = 0,
    RESETING,
    WAIT_CAM_RESET,
    READY,
    RUN,
};

enum ChainStat
{
    STOP = 0,
    RUNNING
};

typedef struct _saveImgResult
{
    QString fn;
    bool isSuccess;
} SaveImgResult;


typedef struct _packStatInfo
{
    bool valid;
    PackStat packStat;
    ChainStat frontChainStat;
    ChainStat backChainStat;
    int alarmMsg;
} PackStatInfo;


enum ImageFormat
{
    ARGB32
};


typedef struct _ImageInfo
{
    int width = 0;
    int height = 0;
    int deep = 1;
    int type;
    RES res;
    QString picName;
    void * imgdata = nullptr;
    int32_t nPixelFormat = GX_PIXEL_FORMAT_UNDEFINED;
    QDateTime time;
    QString lineName;
    QString chainName;
    QStringList featNameList;
    void deleteImageData()
    {
        if (imgdata != nullptr)
        {
            delete  imgdata;
            imgdata = nullptr;
        }
    }
} ImageInfo;

enum ResultValueType
{
    BOOL,
};

struct ResultPair
{
    ResultPair(QString n_, QString v_) { name = n_; value = v_ ;}
    QString name;
    QString value;
    ResultValueType valueType;
};

template<class I>
class iResult
{
public:
    iResult(int caller_key_) { _caller_key = caller_key_; _content = 0; }
    virtual ~iResult() {}

    int callerKey() const { return _caller_key; }

    // ensure the caller get the right result
    virtual bool hasContent(I s_, I t_) const {
        return ((s_ & t_) == t_) && ((_content & t_) == t_);
    }
    // check whether the result exist or not
    virtual bool hasContent(I s_) const {
        return ((~_content) & s_) == 0;
    }
    virtual void addContent(I i_) {
        _content |= i_;
    }

protected:
    int _caller_key;
    int _content = 0;
};

} } }

#endif // IRESULT_H
