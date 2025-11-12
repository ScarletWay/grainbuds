#-------------------------------------------------
#
# Project created by QtCreator 2017-05-03T17:13:23
#
#-------------------------------------------------

QT       += core gui serialport network sql serialbus ftp sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = grainbuds
TEMPLATE = app

QTPLUGIN *= qsqlmysql

#MYSQL_PATH = $$PWD/../src/libs/mysql_driver/linux
#MYSQL_LIB = mysqlclient


INCLUDEPATH += ./gxView

#QMAKE_LFLAGS += -L/usr/lib -L./ -Wl,--rpath=.:/usr/lib
#QMAKE_LFLAGS += -Wl,--rpath=/usr/local/lib
#QMAKE_LFLAGS += -fsanitize=address
LIBS+= -lgxiapi

SOURCES += main.cpp\
        mainwindow.cpp \
    imagelabel.cpp \
    grainbudssetting.cpp \
    ccdadapter.cpp \
    grainbudscontroller.cpp \
    Common.cpp \
    grainbudsnetcommand.cpp \
    mbcrc.cpp \
    threadableobject.cpp \
    net_adapter/net_adapter.cpp \
    net_adapter/net_factory.cpp \
    net_adapter/net_ftpuploader.cpp \
    net_adapter/net_modbus.cpp \
    net_adapter/net_module.cpp \
    net_adapter/net_parameter.cpp \
    net_adapter/net_result.cpp \
    net_adapter/net_tcpclient.cpp \
    net_adapter/net_tcpserver.cpp \
    algoadapter.cpp \
    algoresult.cpp \
    grainbudsalgoresults.cpp \
    imoveable.cpp \
    net_adapter/net_udp.cpp \
    dbadapter.cpp \
    net_adapter/net_http.cpp \
    spdiroperation.cpp

HEADERS  += mainwindow.h \
    unistdclose.h \
    stable.h \
    imagelabel.h \
    grainbudsalgoresults.h \
    grainbudssetting.h \
    grainbudsconstants.h \
    algoadapter.h \
    algoresult.h \
    grainbudscontroller.h \
    grainbudsclientmsgcode.h \
    qunsortedmap.h \
    $$files(./gxView/*.h) \
    Common.h \
    grainbudsnetcommand.h \
    mbcrc.h \
    threadableobject.h \
    imoveable.h \
    ithreadable.h \
    gxView/DxImageProc.h \
    gxView/GxIAPI.h \
    net_adapter/net_adapter.h \
    net_adapter/net_factory.h \
    net_adapter/net_ftpuploader.h \
    net_adapter/net_modbus.h \
    net_adapter/net_module.h \
    net_adapter/net_parameter.h \
    net_adapter/net_result.h \
    net_adapter/net_tcpclient.h \
    net_adapter/net_tcpserver.h \
    ccdadapter.h \
    grainbudsclientmsgcode.h \
    ithreadable.h \
    qunsortedmap.h \
    stable.h \
    unistdclose.h \
    iparameter.h \
    net_adapter/iadapter.h \
    net_adapter/iresult.h \
    net_adapter/net_udp.h \
    dbadapter.h \
    net_adapter/net_http.h \
    spdiroperation.h

FORMS    += mainwindow.ui

include($$PWD/algo/algo.pri)

include($$PWD/venus_common/venus_common.pri)
# 3rd party libraries
include($$PWD/libs/3rdPartyLibs.pri)

PRECOMPILED_HEADER += stable.h

#define test
test {
    DEFINES *= _TEST
}


wlog {
    DEFINES *= _FILE_LOG
}

# platform defines
windows {
    DEFINES *= _WINDOWS
}
osx {
    DEFINES *= _OSX
    QMAKE_MAC_SDK = macosx10.12
}
linux {
    camsetting_ini_files = $$PWD/grainbuds.ini \
                           $$PWD/algo.ini             \
                           $$PWD/default_style.qss  \
                           #$$PWD/data.raw    \
                           $$PWD/update.sh

    copy_camsetting_ini.commands = $(COPY_DIR) $$PWD/*.ini $$OUT_PWD

    first.depends += $(first) copy_camsetting_ini
    export(first.depends)
    export(copy_camsetting_ini.commands)
    QMAKE_EXTRA_TARGETS += first copy_camsetting_ini
    xilinx {
        DEFINES *= _XILINX
        camsetting_ini.files = $$camsetting_ini_files
        camsetting_ini.path = /mnt/$$TARGET
        target.path = /mnt/$$TARGET
        INSTALLS +=  camsetting_ini target
    } else {
        DEFINES *= _LINUX
    }
}

DISTFILES += \
    ftpServerSetting.ini \
    algo.ini \
    default_style.qss \
    grainbuds.ini \
    evaparamlist
