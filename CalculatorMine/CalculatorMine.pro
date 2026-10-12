QT       += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = CalculatorMine
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h

FORMS += \
    mainwindow.ui

# 强制编译器按 UTF-8 读源码，避免 Windows 系统码页（GBK）导致乱码
contains(QMAKE_CXX, g++) {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}
