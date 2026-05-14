/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (main.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "mainwindow.h"
#include "loggingmanager.h"
#include "licensetimeguard.h"
#include "licensemanager.h"
#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QSettings>
#include "iostream"
#include <libgen.h>

// 26.3.19 first release version
#define CURRENTVERSION "26.05.14"
char * VERSION;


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
    a.setWindowIcon(QIcon(":/xm_icon.png"));

    // set application text codec and font
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
#ifdef _XILINX
    QFont font("WenQuanYi Micro Hei", 14);
    a.setFont(font);
#endif

    {
        const QString ramdisk = QDir::cleanPath(SP_GRAINBUDS_RAMDISK_PATH);
        const QFileInfo info(ramdisk);
        const QString logDir = (info.exists() && info.isDir())
                                   ? QDir(ramdisk).filePath(QStringLiteral("logs"))
                                   : QString();
        LoggingManager::install(logDir, QStringLiteral("xm.log"));
    }

    // License manager and time guard
    QSettings appSettings("grainbuds.ini", QSettings::IniFormat);
    LicenseManager licenseManager(&appSettings);

    LicenseTimeGuard timeGuard(&licenseManager);
    bool timeOk = timeGuard.checkTimeIntegrity();
    if (!timeOk) {
        QMessageBox::warning(nullptr, QStringLiteral("系统异常"),
            QStringLiteral("系统环境异常，请联系供应商。"));
    }

    MainWindow w(&timeGuard, &licenseManager);
    w.showMaximized();
    std::set_terminate([](){std::cout << "terminated!" <<std::endl;std::abort();});
    a.exec();

    return 0;

}
