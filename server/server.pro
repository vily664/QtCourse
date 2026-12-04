QT       += core gui network widgets

TARGET    = ChatServer
TEMPLATE  = app
CONFIG   += c++11
DESTDIR   = $$PWD/../bin

INCLUDEPATH += $$PWD/../common

LIBS += -L$$OUT_PWD/../common -lcommon
PRE_TARGETDEPS += $$OUT_PWD/../common/libcommon.a

SOURCES += \
    main.cpp \
    chatserver.cpp \
    chatsession.cpp \
    serverwindow.cpp

HEADERS += \
    chatserver.h \
    chatsession.h \
    serverwindow.h