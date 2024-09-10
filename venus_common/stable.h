/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (stable) is part of the Speedpro Venus project.
**
**************************************************************************/
#ifndef COMMON_STABLE_H
#define COMMON_STABLE_H

// QT
#include <QtCore>
#include <QtGui>
#include <QtWidgets>
#include <QtNetwork/QNetworkInterface>

//log4qt library
#include <log4qt/inc.h>

#define SP_VENUS_CODE_NAME ("UTF-8")

#ifdef _WINDOWS
#define CHS(s) QString(s)
#else
#define CHS(s) QString::fromLocal8Bit(s)
#endif
#define DATE_FORMAT       "yyyy-MM-dd"
#define TIME_FORMAT       "hh:mm:ss"
#define DATE_TIME_FORMAT  "yyyy-MM-dd hh:mm:ss"
#define DEFAULT_DATE_TIME (QDateTime::fromString("1970-01-01 12:00:00", DATE_TIME_FORMAT))
#define DEFAULT_DATE      (QDate::fromString("1970-01-01 12:00:00", DATE_TIME_FORMAT))
#define DEFAULT_TO_DATE   (QDate::fromString("2999-12-31 23:59:59", DATE_TIME_FORMAT))

#ifdef _WINDOWS
#define EOL "\r\n"
#endif
#if (defined _LINUX) || (defined _XILINX)
#define EOL "\n"
#endif
#ifdef _OSX
#define EOL "\r"
#endif

#define VENUS_WEB_SERVICE        "WEB_SERVICE"
#define VENUS_SERIALPORT_SERVICE "SERIALPORT_SERVICE"
#define VENUS_DB_SERVICE         "DB_SERVICE"
#define VENUS_PROCESS_SERVICE    "PROCESS_SERVICE"

#endif // COMMON_STABLE_H
