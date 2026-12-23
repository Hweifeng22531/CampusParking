QT += core gui widgets network sql charts

CONFIG += c++17

TEMPLATE = app
TARGET = ParkingMonitor

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    parkingserver.cpp \
    serverworker.cpp \
    database.cpp \
    spotmapwidget.cpp \
    spottablemodel.cpp

HEADERS += \
    mainwindow.h \
    parkingserver.h \
    serverworker.h \
    database.h \
    spotmapwidget.h \
    spottablemodel.h \
    spotinfo.h

include(../ParkingCore/parkingcore.pri)
