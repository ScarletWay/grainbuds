# *******************************************************************************
#
# package:     ccd
# file:        ccd.pri
# created:     September 2017
# author:      Speedpro
#
# Copyright (C) 2017 Wuxi Speedpro Ltd.
# Contact: http://www.speedpro.cn/
# 
# *******************************************************************************

INCLUDEPATH += $$PWD
DEPENDPATH += $$PWD
HEADERS += \
    $$PWD/ccddev.h
    $$PWD/ccddev_c.h

LIBS += -L$$PWD -lccddev
LIBS += -L$$PWD -lds28e01
    
