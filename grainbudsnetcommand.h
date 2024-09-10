/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (ariesserialcommand.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef ARIESSERIALCOMMAND_H
#define ARIESSERIALCOMMAND_H

#include "stable.h"

namespace Speedpro { namespace Venus { namespace GrainBuds {

enum GRAINBUDS_NET_CMD
{
    GRAINBUDS_NET_NULL = 0,
    GRAINBUDS_NET_GET_CAMERA_IP = 0x40,//camera->plc,get camer ip
    GRAINBUDS_NET_RET_CAMERA_IP = 0x41,//camera->plc
    GRAINBUDS_NET_RESET = 0x42,//plc->camera,复位
    GRAINBUDS_NET_READY = 0x43,//camera->plc
    GRAINBUDS_NET_BEAT_QUERY = 0x44,//plc->camera,查询当前节拍是否完成
    GRAINBUDS_NET_BEAT_ANSWER = 0x45,//camera->plc
    GRAINBUDS_NET_GET_RESULT = 0x52,//plc->camera
    GRAINBUDS_NET_GET_RESULT_RET = 0x53,//camera->plc,获取结果
    GRAINBUDS_NET_GET_LAST_RESULT = 0x54,//plc->camera
    GRAINBUDS_NET_RESULT_SYNC = 0x56,//plc->camera
    GRAINBUDS_NET_HEART_BEAT_QRY = 0x58,//plc->camera
    GRAINBUDS_NET_HEART_BEAT_ANS = 0x59,//plc->camera
};

class GrainBudsNetCommand
{
public:
    GrainBudsNetCommand(GRAINBUDS_NET_CMD cmd_, char v_);

    QByteArray toSerialData();

private:
    QByteArray  _data;
};

} } }
#endif // ARIESSERIALCOMMAND_H
