#-------------------------------------------------
#
# Project created by QtCreator 2017-04-11T11:44:56
#
#-------------------------------------------------

QT       -= gui

TARGET = algo
TEMPLATE = lib
CONFIG += c++14

QMAKE_CXXFLAGS = -v
QMAKE_MAC_SDK = macosx10.13



algo_stable_path = ../../vck
INCLUDEPATH += \
               $${algo_stable_path}/modules/vck/include \
               $${algo_stable_path}/modules/vckna/include \
               $${algo_stable_path}/modules/vcknn/include \
               /usr/local/include \
               /usr/include/opencv4 \
               $${algo_stable_path}/prog

DEPENDPATH += $$PWD/.

        DESTDIR = $$PWD/linux/
        OBJECTS_DIR = $$PWD/.linux_obj/
        LIBS += -L$${algo_stable_path}/build/prog -lkfs_fld \
                -L$${algo_stable_path}/build/prog -lkfs_bld \
                -L$${algo_stable_path}/build/prog -lkfs_crk \
                -L$${algo_stable_path}/build/modules/vck -lvck \
                -L$${algo_stable_path}/build/modules/vckna -lvckna

SOURCES += \
           $$PWD/$${algo_stable_path}/prog/flda.cpp \
           $$PWD/$${algo_stable_path}/prog/blda.cpp \
           $$PWD/$${algo_stable_path}/prog/alg.cpp \
           $$PWD/$${algo_stable_path}/prog/crka.cpp

HEADERS += \
           $$PWD/$${algo_stable_path}/prog/alg.h \
           $$PWD/$${algo_stable_path}/prog/flda.h \
           $$PWD/$${algo_stable_path}/prog/blda.h \
           $$PWD/$${algo_stable_path}/prog/crka.h

system(cp -a $${algo_stable_path}/build/modules/vckna/libvckna.so* $${algo_stable_path}/build/modules/vck/libvck.so* $${algo_stable_path}/build/prog/libkfs_fld.so* $${algo_stable_path}/build/prog/libkfs_bld.so* $${algo_stable_path}/build/prog/libkfs_crk.so* $$DESTDIR)


