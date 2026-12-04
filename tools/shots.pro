QT       += core gui network widgets

TARGET    = ChatRoomShots
TEMPLATE  = app
CONFIG   += c++11 console
DESTDIR   = $$PWD/../bin

INCLUDEPATH += $$PWD/../common $$PWD/../server $$PWD/../client

LIBS += -L$$OUT_PWD/../common -lcommon
PRE_TARGETDEPS += $$OUT_PWD/../common/libcommon.a

SOURCES += \
    shots.cpp \
    ../server/chatserver.cpp \
    ../server/chatsession.cpp \
    ../server/serverwindow.cpp \
    ../client/chatclient.cpp \
    ../client/clientwindow.cpp

HEADERS += \
    ../server/chatserver.h \
    ../server/chatsession.h \
    ../server/serverwindow.h \
    ../client/chatclient.h \
    ../client/clientwindow.h