# Battery Software Simulator as its own program (without the OpenEPT GUI).
# Same simulator as in the GUI (../simulator.pri); only the live device data
# source is not available here.

TARGET   = BSS
TEMPLATE = app

include(../simulator.pri)

INCLUDEPATH += $$PWD                      # Chart/qcustomplot.h
SOURCES     += main.cpp Chart/qcustomplot.cpp
HEADERS     += Chart/qcustomplot.h
