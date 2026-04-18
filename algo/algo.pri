#-------------------------------------------------
#
# Project created by QtCreator 2017-04-11T11:44:56
#
#-------------------------------------------------
system(cd $$PWD && qmake algo.pro CONFIG+=linux CONFIG+=release && make -j8)

algo_stable_path = ../../vck/vcklib/

INCLUDEPATH += $$PWD/$${algo_stable_path}/include \
               $$PWD/$${algo_stable_path}/include/CSerialPort \
               $$PWD/$${algo_stable_path}/include/vck \
               $$PWD/$${algo_stable_path}/include/vckna \
               $$PWD/$${algo_stable_path}/include/vcknn \
               /usr/local/include \
               /usr/include/opencv4 \
               /usr/include/eigen3



linux{
        LIBS += -L$${algo_stable_path}/lib -lkfs_fld \
                -L$${algo_stable_path}/lib -lkfs_bld \
                -L$${algo_stable_path}/lib -lkfs_crk \
                -L$${algo_stable_path}/lib -lvck \
                -L$${algo_stable_path}/lib -lvckna \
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

linux {
    # Deploy algo shared libraries to remote target
    algolibs.files = $$files($$PWD/linux/lib*.so*)
    algolibs.path = /mnt/grainbuds/algo
    INSTALLS += algolibs
}



