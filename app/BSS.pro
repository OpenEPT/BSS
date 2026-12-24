# Battery Software Simulator as its own program (without the rest of the
# OpenEPT GUI). Same simulator as in the GUI (../simulator.pri); only the live
# device data source is not available here.
#
# The display components (Plot, QCustomPlot, icons) are the OpenEPT GUI's, so
# this build needs a checkout of OpenEPT/GUI. It is found, first one wins:
#   1. qmake OPENEPT_GUI=/path/to/GUI          (the repository root)
#   2. environment variable OPENEPT_GUI
#   3. BSS checked out as the GUI submodule (GUI/Source/Simulator)
#   4. a GUI checkout next to BSS: ../GUI or ../OpenEPT-GUI

TARGET   = BSS
TEMPLATE = app

isEmpty(OPENEPT_GUI): OPENEPT_GUI = $$(OPENEPT_GUI)
isEmpty(OPENEPT_GUI): exists($$PWD/../../Windows/Plot/plot.h):                    OPENEPT_GUI = $$clean_path($$PWD/../../..)
isEmpty(OPENEPT_GUI): exists($$PWD/../../GUI/Source/Windows/Plot/plot.h):         OPENEPT_GUI = $$clean_path($$PWD/../../GUI)
isEmpty(OPENEPT_GUI): exists($$PWD/../../OpenEPT-GUI/Source/Windows/Plot/plot.h): OPENEPT_GUI = $$clean_path($$PWD/../../OpenEPT-GUI)
!exists($$OPENEPT_GUI/Source/Windows/Plot/plot.h) {
    error("OpenEPT GUI not found (needed for Plot, QCustomPlot and icons). Build with qmake OPENEPT_GUI=/path/to/GUI or set the OPENEPT_GUI environment variable.")
}
message("Display components from the OpenEPT GUI: $$OPENEPT_GUI")
GUI_SOURCE = $$OPENEPT_GUI/Source

include(../simulator.pri)

INCLUDEPATH += $$GUI_SOURCE
SOURCES     += main.cpp \
               $$GUI_SOURCE/Windows/Plot/plot.cpp \
               $$GUI_SOURCE/Chart/qcustomplot.cpp
HEADERS     += $$GUI_SOURCE/Windows/Plot/plot.h \
               $$GUI_SOURCE/Chart/qcustomplot.h
RESOURCES   += $$GUI_SOURCE/resource.qrc
