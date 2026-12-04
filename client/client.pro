QT       += core gui network widgets

TARGET    = ChatClient
TEMPLATE  = app
CONFIG   += c++11
DESTDIR   = $$PWD/../bin

INCLUDEPATH += $$PWD/../common

LIBS += -L$$OUT_PWD/../common -lcommon
PRE_TARGETDEPS += $$OUT_PWD/../common/libcommon.a

SOURCES += \
    main.cpp \
    chatclient.cpp \
    clientwindow.cpp

HEADERS += \
    chatclient.h \
    clientwindow.h