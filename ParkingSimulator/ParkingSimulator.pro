QT += core network
QT -= gui

CONFIG += console c++17
CONFIG -= app_bundle

TEMPLATE = app
TARGET = ParkingSimulator

SOURCES += \
    main.cpp \
    simulator.cpp

HEADERS += \
    simulator.h

include(../ParkingCore/parkingcore.pri)
