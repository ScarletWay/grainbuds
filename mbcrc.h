/**************************************************************************
**
** Copyright (C) 2022 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (mbcrc.h) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef MBCRC_H
#define MBCRC_H
#include <QString>

class mbcrc
{
public:
    mbcrc();
    static ushort calcCRC16( uchar * pucFrame, ushort usLen );
};

#endif // MBCRC_H
