#-------------------------------------------------
#
# Project created by QtCreator 2017-04-11T11:44:56
#
#-------------------------------------------------

QT       -= gui
CONFIG += c++14
TARGET = algoexe
TEMPLATE = app

DEFINES += ALGO_LIBRARY HAVE_CONFIG_H

QMAKE_CXXFLAGS = -v
QMAKE_MAC_SDK = macosx10.13

algo_stable_path = ../../../gitlab/algo_virgo/vck
INCLUDEPATH += $${algo_stable_path}/prog \
               $${algo_stable_path}/modules/vck/include \
               $${algo_stable_path}/modules/vckna/include \
               $${algo_stable_path}/modules/vcknn/include
               /usr/local/include

DEPENDPATH += $$PWD/.

windows {
    DEFINES -= UNICODE
    LIBS += -lgdi32
}

linux {
        DESTDIR = $$PWD/linux/
        OBJECTS_DIR = $$PWD/.xilinx_obj/
        LIBS += -L$${algo_stable_path}/build/prog -lkfs_fld \
                -L$${algo_stable_path}/build/prog -lkfs_bld \
                -L$${algo_stable_path}/build/prog -lkfs_crk \
                -L$${algo_stable_path}/build/modules/vck -lvck \
                -L$${algo_stable_path}/build/modules/vckna -lvckna \
                -L$$PWD/linux -lalgo \
                -L/usr/local/lib -lopencv_imgproc \
                -L/usr/local/lib -lopencv_core

    }


SOURCES += \
  $$PWD/$${algo_stable_path}/prog/kfs_fld_test.cpp
#    $$PWD/$${algo_stable_path}/prog/kfs_bld_test.cpp
   # $$PWD/$${algo_stable_path}/prog/kfs_crk_test.cpp


linux {
    xilinx {
        target.path = /mnt/$$TARGET
        algolib.files = $$system(ls -d -1 $$PWD/xilinx/lib*)
        algolib.path = /usr/lib
        INSTALLS += target algolib
    }
}

