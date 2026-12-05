QT += core gui quick quickcontrols2 testlib dbus sql
CONFIG += c++17 testcase
TARGET = artaku_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += \
    ../src/backend.h \
    ../src/calculator.h \
    ../src/cli.h \
    ../src/database.h \
    ../src/filepicker.h \
    ../src/portalfilepicker.h \
    ../src/theme.h \
    ../src/translator.h

SOURCES += \
    artaku_tests.cpp \
    ../src/backend.cpp \
    ../src/calculator.cpp \
    ../src/cli.cpp \
    ../src/database.cpp \
    ../src/portalfilepicker.cpp \
    ../src/theme.cpp \
    ../src/translator.cpp
