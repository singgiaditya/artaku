QT += core gui qml quick quickcontrols2 dbus sql

CONFIG += c++17 release
TARGET = artaku
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/calculator.h \
    src/cli.h \
    src/database.h \
    src/filepicker.h \
    src/portalfilepicker.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/backend.cpp \
    src/calculator.cpp \
    src/cli.cpp \
    src/database.cpp \
    src/main.cpp \
    src/portalfilepicker.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
