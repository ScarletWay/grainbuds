###############################################################################
#
# Copyright (C) 2017 Wuxi Speedpro Ltd.
# Contact: http://www.speedpro.cn/
#
# This file is part of the Speedpro Venus project.
#
###############################################################################

QWT_LIBS = $$PWD
INCLUDEPATH += $${QWT_LIBS}/qwt_include

osx {
    LIBS += -F$${QWT_LIBS}/macos_x64 -framework qwt
    qwt_framework.files = $${QWT_LIBS}/macos_x64/qwt.framework
    qwt_framework.path = Contents/MacOS
    QMAKE_BUNDLE_DATA += qwt_framework

    unit_test {
        # for unit test on MACOS, copy lib files to output folder
        copyqwt.commands = rm -r -f $$OUT_PWD/qwt.framework && $(COPY_DIR) $${QWT_LIBS}/macos_x64/qwt.framework $$OUT_PWD
        first.depends += $(first) copyqwt
        export(first.depends)
        export(copyqwt.commands)
        QMAKE_EXTRA_TARGETS += first copyqwt
    }
}

windows {
    CONFIG(debug, debug|release) { QWT_LIB = qwtd } else { QWT_LIB = qwt }
    LIBS += -L$${QWT_LIBS}/windows_x86 -l$${QWT_LIB}
    copyqwt.commands = $(COPY_DIR) \"$$replace(QWT_LIBS, /, \\)\\windows_x86\\$${QWT_LIB}.dll\" \"$$replace(OUT_PWD, /, \\)\"
    first.depends += $(first) copyqwt
    export(first.depends)
    export(copyqwt.commands)
    QMAKE_EXTRA_TARGETS += first copyqwt
}

linux {
    xilinx {
        QWT_ARCH = arm_xilinx_x86
    } else {
        QWT_ARCH = gnu_linux_x64
    }
    LIBS += -L$${QWT_LIBS}/$${QWT_ARCH} -lqwt
    copyqwt.commands = $(COPY_DIR) $$QWT_LIBS/$${QWT_ARCH}/*.so* $$OUT_PWD
    first.depends += $(first) copyqwt
    export(first.depends)
    export(copyqwt.commands)
    QMAKE_EXTRA_TARGETS += first copyqwt

    xilinx {
        qwtlib.files = $$system(ls -d -1 $${QWT_LIBS}/$${QWT_ARCH}/*)
        qwtlib.path = /usr/lib
        INSTALLS += qwtlib
    }
}
