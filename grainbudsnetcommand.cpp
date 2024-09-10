/**************************************************************************
**
** Copyright (C) 2019 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (ariesserialcommand.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "grainbudsnetcommand.h"

using namespace Speedpro::Venus::GrainBuds;

GrainBudsNetCommand::GrainBudsNetCommand(GRAINBUDS_NET_CMD cmd_, char v_)
{
    _data.append((char)0x00);
    _data.append((char)0x01);
    _data.append((char)cmd_);
    _data.append(v_);
}


QByteArray GrainBudsNetCommand::toSerialData()
{
    QByteArray d;

    //QDataStream stream(&d, QIODevice::WriteOnly);
    d.append((char)0x03); // package header

    d.append(_data);

    d.append((char)0x03); // package end

    return d;
}
