QT       += core
QT       -= gui

TEMPLATE = lib
CONFIG  += staticlib c++11
CONFIG  -= app_bundle

TARGET   = common
DESTDIR  = $$OUT_PWD

SOURCES += protocol.cpp
HEADERS += protocol.h