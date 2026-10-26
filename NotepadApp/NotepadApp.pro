QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = NotepadApp
TEMPLATE = app

# 资源文件
RESOURCES += res.qrc

SOURCES += \
        main.cpp \
        mainwindow.cpp \
        codeeditor.cpp \
        finddialog.cpp \
        replacedialog.cpp

HEADERS += \
        mainwindow.h \
        codeeditor.h \
        finddialog.h \
        replacedialog.h

FORMS += \
        mainwindow.ui \
        finddialog.ui \
        replacedialog.ui
