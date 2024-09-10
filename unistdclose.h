/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (unistdclose) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef UNISTDCLOSE_H
#define UNISTDCLOSE_H

#include "unistd.h"

int unistdclose(int __fd){ return close ( __fd);}

#endif // UNISTDCLOSE_H
