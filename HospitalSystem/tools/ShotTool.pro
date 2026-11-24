QT += core gui sql
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET   = ShotTool
TEMPLATE = app
CONFIG  += c++11 console

INCLUDEPATH += ../src

SOURCES += \
    shotmain.cpp \
    ../src/uihelpers.cpp \
    ../src/databasemanager.cpp \
    ../src/patientrecord.cpp \
    ../src/patientmodel.cpp \
    ../src/sexdelegate.cpp \
    ../src/logindialog.cpp \
    ../src/patientdialog.cpp \
    ../src/doctordialog.cpp \
    ../src/departmentdialog.cpp \
    ../src/querypage.cpp \
    ../src/mainwindow.cpp

HEADERS += \
    ../src/common.h \
    ../src/uihelpers.h \
    ../src/databasemanager.h \
    ../src/patientrecord.h \
    ../src/patientmodel.h \
    ../src/sexdelegate.h \
    ../src/logindialog.h \
    ../src/patientdialog.h \
    ../src/doctordialog.h \
    ../src/departmentdialog.h \
    ../src/querypage.h \
    ../src/mainwindow.h
