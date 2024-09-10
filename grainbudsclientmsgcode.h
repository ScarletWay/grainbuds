/**************************************************************************
**
** Copyright (C) 2018 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (grainbudsclientmsgcode) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef GRAINBUDSCLIENTMSGCODE_H
#define GRAINBUDSCLIENTMSGCODE_H

namespace Speedpro { namespace Venus { namespace GrainBuds {

enum GRAINBUDS_MSGCODE
{
    CCD1_OPEN_FAILED,
    CCD1_OPEN_SUCCESS,
    CCD2_OPEN_FAILED,
    CCD2_OPEN_SUCCESS,
    SP_OPEN_FAILED,
    SP_OPEN_SUCCESS,
    SP_DATA,
    CCD_CONFIG_VAL,
    ALGO_INIT_SUCCESS,
    RESET_SYSTEM
};


} } }

#endif // GRAINBUDSCLIENTMSGCODE_H
