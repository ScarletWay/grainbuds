/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (stable) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef STABLE_H
#define STABLE_H

#include <QApplication>
#include <QJsonObject>
#include <QJsonArray>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/times.h>
#include <sys/vtimes.h>
#include <iostream>
#include <thread>
#include "mutex"
#include <qfile.h>
#include <qthread.h>
#include <qsettings.h>
#include <qtimer.h>
#include <qdatetime.h>
#include <stdint.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <termios.h>
#include <math.h>
#include <sched.h>
#include <QtSerialPort>
#include <signal.h>
#include <sched.h>
#include <grainbudsconstants.h>
#include "grainbudssetting.h"
#include <log4qt/inc.h>
#include "spdiroperation.h"
#include "mbcrc.h"

//#define SP_PRINTSTD(s) std::cout << s.toStdString() << std::endl
//#define SP_PRINT(s) if(logLvl > 0) std::cout << ((QTime::currentTime().toString("hh:mm:ss.zzz") + " Thread ID:0x" + QString::number((long)(QThread::currentThreadId()), 16) + "  " +s).toStdString()) << std::endl;
//#define SP_PRINT_ERR(s) if(logLvl > 0) printf("\033[31m %s Thread ID:0x%s  %s \033[0m \n",QTime::currentTime().toString("hh:mm:ss.zzz").toStdString().c_str(),QString::number((uint)(QThread::currentThreadId()), 16).toStdString().c_str(),QString(s).toStdString().c_str());

#define PROC_MEM_INFO_FILE "/proc/self/status"
#define CPU_STAT_FILE "/proc/stat"
#define CPU_INFO_FILE "/proc/cpuinfo"
#define CCD_DEV_NAME   "/dev/ar0134_bottom"
#define CCD_WIDTH  1280
#define CCD_HEIGHT 960
#define CCD_MMAP_HEIGHT 965
#define CCD_HEADOFFSET 1280 * 2
#define CCD_DEEP   4
#define CCD_SIZE   (CCD_WIDTH * CCD_HEIGHT * CCD_DEEP)
#define CCD_MMAP_SIZE   (CCD_WIDTH * CCD_MMAP_HEIGHT * CCD_DEEP)
#define CCD_PIX    (CCD_WIDTH * CCD_HEIGHT)
#define CCD_MMAP_PIX    (CCD_WIDTH * CCD_HEIGHT)
#define CCD_PIX_SIZE       (CCD_WIDTH * CCD_HEIGHT)
#define AR0134_MAGIC 244
#define CCD_READ_REGIST  _IOWR(AR0134_MAGIC, 0, int)
#define CCD_WRITE_REGIST _IOWR(AR0134_MAGIC, 1, int)

#define CCD_CTL_READ_REGIST  _IOWR(AR0134_MAGIC, 3, int)
#define CCD_CTL_WRITE_REGIST _IOWR(AR0134_MAGIC, 4, int)

#endif // STABLE_H
