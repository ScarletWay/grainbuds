/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (main.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "mainwindow.h"
#include "licensetimeguard.h"
#include "licensemanager.h"
#include <QApplication>
#include <QMessageBox>
#include <QSettings>
#include "iostream"
#include <libgen.h>

// 26.3.19 first release version
#define CURRENTVERSION "26.3.19"
char * VERSION;

int logLvl = 0; // 0 means no log
Log4Qt::Logger * _logger = nullptr;
int main(int argc, char *argv[])
{
    chdir(dirname(argv[0]));
    VERSION = CURRENTVERSION;
    if(argc > 1)
    {
        if(strncmp(argv[1], "--version", 9) == 0 || strncmp(argv[1], "-v", 2) == 0)
        {
            std::cout << "version:" << VERSION << std::endl;
            return 0;
        }
    }

    QApplication a(argc, argv);

    // retrieve log level from command line
    foreach(QString s, QCoreApplication::arguments())
    {
        if (s.startsWith("-log"))
        {
            bool isok = false;
            int lvl = s.replace("-log", "").toInt(&isok);
            if (isok)
                logLvl = lvl;
            break;
        }
    }

    // set application text codec and font
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
#ifdef _XILINX
    QFont font("WenQuanYi Micro Hei", 14);
    a.setFont(font);
#endif

    // License time guard: detect system clock tampering
    LicenseTimeGuard timeGuard;
    bool timeOk = timeGuard.checkTimeIntegrity();
    if (!timeOk) {
        QMessageBox::warning(nullptr, QStringLiteral("系统异常"),
            QStringLiteral("系统环境异常，请联系供应商。"));
    }

    // License manager
    QSettings appSettings("grainbuds.ini", QSettings::IniFormat);
    LicenseManager licenseManager(&appSettings);

    MainWindow w(&timeGuard, &licenseManager);
    w.showMaximized();
    if (timeOk) {
        timeGuard.start();
    }
    std::set_terminate([](){std::cout << "terminated!" <<std::endl;std::abort();});
    a.exec();

    return 0;

}
