###############################################################################
#
# Copyright (C) 2017 Wuxi Speedpro Ltd.
# Contact: http://www.speedpro.cn/
#
# This file is part of the Speedpro Venus project.
#
###############################################################################
QT *= network

INCLUDEPATH += $$PWD/..
DEPENDPATH += $$PWD/..
PRECOMPILED_HEADER += $$PWD/stable.h
HEADERS += \
    $$PWD/call_once.h \
    $$PWD/singleton.h \
    $$PWD/globalsetting.h \
    $$PWD/inc.h \
    $$PWD/stable.h \
    $$PWD/objectfactory.h \
    $$PWD/utilities.h \
    $$PWD/systemstatus.h \
    $$PWD/qaesencryption.h

SOURCES += \
    $$PWD/globalsetting.cpp \
    $$PWD/objectfactory.cpp \
    $$PWD/qaesencryption.cpp

ini_files = $$PWD/Venus_Global_Setting.ini $$PWD/Venus_Database.ini
OTHER_FILES += $$ini_files

# depoly *.ini files

osx {
    resources.files += $$ini_files
    resources.path = Contents
    QMAKE_BUNDLE_DATA += resources
}

windows {
    copyini.commands = $(COPY_DIR) \"$$replace(PWD, /, \\)\*.ini\" \"$$replace(OUT_PWD, /, \\)\"
    first.depends += $(first) copyini
    export(first.depends)
    export(copyini.commands)
    QMAKE_EXTRA_TARGETS += first copyini
}

linux {
    copyini.commands = $(COPY_DIR) $$PWD/*.ini $$OUT_PWD
    first.depends += $(first) copyini
    export(first.depends)
    export(copyini.commands)
    QMAKE_EXTRA_TARGETS += first copyini

    xilinx {
        DEFINES *= _XILINX
        ini.files = $$ini_files
        ini.path = /mnt/$$TARGET
        INSTALLS += ini
    }
}
