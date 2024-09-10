INCLUDEPATH += $$PWD/..
DEPENDPATH += $$PWD/..

DEFINES += QTCSV_LIBRARY

HEADERS += \
        $$PWD/qtcsv_global.h \
        $$PWD/writer.h \
        $$PWD/variantdata.h \
        $$PWD/stringdata.h \
        $$PWD/reader.h \
        $$PWD/abstractdata.h \
        $$PWD/filechecker.h \
        $$PWD/contentiterator.h \
        $$PWD/symbols.h \
        $$PWD/inc.h

        
            
            
SOURCES += \
        $$PWD/writer.cpp \
        $$PWD/variantdata.cpp \
        $$PWD/stringdata.cpp \
        $$PWD/reader.cpp \
        $$PWD/contentiterator.cpp
