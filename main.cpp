/**************************************************************************
**
** Copyright (C) 2017 Wuxi Speedpro Ltd.
** Contact: http://www.speedpro.cn/
**
** This file (main.cpp) is part of the Speedpro Venus project.
**
**************************************************************************/
#include "mainwindow.h"
#include <QApplication>
#include "iostream"
#include <libgen.h>

//1.0.0112 first test version
//1.0.0221 do not handle picture and send alarm message to plc when more than 40 sticks after last read result
//1.0.0228 can handle trigger no need read result when do not call algo and do not save image
//1.0.0228.1 add gain value for c2
//1.0.0304 fix bug for memory leak when save pic
//1.0.0307 fix for algo first mode
//1.0.0308 check for construct bmp head
//1.0.0309 add bmp and raw static picture
//1.0.0310 fix for picture upload memcpy release bug
//1.0.0314 static ptiture not malloc and release memory
//1.0.0314.1 move stick when level is 2 not 3
//1.0.0321 fix memory bug when save pic
//1.0.0921 modify window name
//1.1.0302 add standard modbus
//1.1.0808 从服务器读取算法参数
//1.1.0813 增加报警
//1.1.0813.1 打印报警编号
//1.1.0814 修改报警编码出错
//1.1.0827 算法报警只报一次,不要一直报警
//1.1.0829 更新算法
//1.1.0830 添加质量异常报警，复位时清除算法内存空间
//1.1.0903 修改写报警和心跳为线圈方式
//1.1.0905 存图时保存csv，读取弓弯信息
//1.1.0906 更新弓弯信息读取的处理
//1.1.0909 上传influx添加链条编号和棒子编号
//1.1.0912 修改报警逻辑
//1.1.0913 把图存为tif格式
//1.1.0913.1 把光源未开启和光源落料的棒子放过去
//1.1.0919 更新光源落料的判断
//1.1.0920 连续３个落料再报警(防止误判落料)
//1.1.0921 将AC全部判为良品
//1.1.0923 打印算法版本号
//1.1 0924 打印弓弯数据
//1.1.0924.1 存图添加算法报警标志位
//1.1.0926 保存内存图
//1.1.1011 修改modbus通讯默认超时时间
//1.1.1023 增加曝光设置的功能，修改modbus通讯bug
//1.1.1104 增加亮度异常报警、算法参数上传、写日志等功能
//1.1.1114 修改-3,-4以及空料的等级处理
//1.1.1118 添加亮度报警
//1.1.1126 添加正光增益，适配正光比背光亮的问题
//1.1.1127 光源未开启和落料时，棒子当好料判断
//1.1.1128 修改不需要调整曝光是默认值是-1的bug
//1.1.1207 add log
//1.1.1209 reset algo and bow queqe when reset
//1.1.1211 添加超时判断
#define CURRENTVERSION "1.1.1211"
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

    MainWindow w;
    //w.show();
    w.showMinimized();
    std::set_terminate([](){std::cout << "terminated!" <<std::endl;std::abort();});
    a.exec();

    return 0;

}
