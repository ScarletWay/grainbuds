#-------------------------------------------------
#
# Project created by QtCreator 2017-04-11T11:44:56
#
#-------------------------------------------------
system(cd $$PWD && qmake algo.pro CONFIG+=linux CONFIG+=release && make -j8)

algo_stable_path = ../../../algo_virgo/vck

INCLUDEPATH += $$PWD/$${algo_stable_path}/prog \
               $$PWD/$${algo_stable_path}/modules/vck/include \
               $$PWD/$${algo_stable_path}/modules/vckna/include \
               $$PWD/$${algo_stable_path}/modules/vcknn/include \
               /usr/local/include

linux{
        LIBS += -L$${algo_stable_path}/build/prog -lkfs_fld \
                -L$${algo_stable_path}/build/prog -lkfs_bld \
                -L$${algo_stable_path}/build/prog -lkfs_crk \
                -L$${algo_stable_path}/build/modules/vck -lvck \
                -L$${algo_stable_path}/build/modules/vckna -lvckna \
                -L$$PWD/linux -lalgo \
                -L/usr/local/lib -lopencv_imgcodecs \
                -L/usr/local/lib -lopencv_imgproc \
                -L/usr/local/lib -lopencv_core

    }

#linux {
#    xilinx {
#        algolib.files = $$system(ls -d -1 $$PWD/xilinx/lib*)
#        algolib.path = /usr/lib
#        INSTALLS += algolib
#    }
#}



