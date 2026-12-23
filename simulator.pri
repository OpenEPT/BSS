# ─────────────────────────────────────────────────────────────────────────────
# Battery Software Simulator (BSS) - the simulator as a qmake module
#
# The one list of the simulator's files. Used by
#   - the OpenEPT GUI    BSS is the git submodule Source/Simulator,
#                        OpenEPT.pro does include(Simulator/simulator.pri)
#   - app/BSS.pro        the simulator as its own program
#
# Display components come from the OpenEPT GUI, so a change there shows up
# in the simulator too. The includer provides them, with the GUI's Source
# folder on the include path:
#   - Windows/Plot/plot.h/.cpp   the GUI Plot (SimPlot derives from it)
#   - Chart/qcustomplot.h/.cpp   QCustomPlot
#   - resource.qrc               the GUI icons (images/NewSet/... used by Plot)
# The GUI build has all of that already; app/BSS.pro takes it from a GUI
# checkout (see there).
#
# A new simulator file is added here only; the GUI picks it up when its
# submodule is moved.
# ─────────────────────────────────────────────────────────────────────────────

QT += widgets printsupport concurrent opengl svg
CONFIG += c++17

DEFINES     += OPENEPT_SIMULATOR
INCLUDEPATH += $$PWD $$PWD/libs/include/algo
DEPENDPATH  += $$PWD $$PWD/libs/include/algo

# Algo (SoC estimation): prebuilt static library, only header openept_algo.h.
# Updated by the OpenEPT/Algo CI, see libs/README_algo.md.
unix:!macx {
    LIBS           += $$PWD/libs/linux/libalgo.a -lm
    PRE_TARGETDEPS += $$PWD/libs/linux/libalgo.a
}
win32 {
    LIBS           += $$PWD/libs/win/libalgo.a
    PRE_TARGETDEPS += $$PWD/libs/win/libalgo.a
}

SIM = $$PWD

SOURCES += \
    $$SIM/core/Algo.cpp \
    $$SIM/core/AlgoRegistry.cpp \
    $$SIM/core/UserAlgos/user_algos.c \
    $$SIM/core/UserAlgos/example_cc.c \
    $$SIM/core/BatteryCurrentGenerator.cpp \
    $$SIM/core/BatteryModel.cpp \
    $$SIM/core/NoiseGenerator.cpp \
    $$SIM/core/PlatformCurrent.cpp \
    $$SIM/core/SimulatorContainer.cpp \
    $$SIM/core/SimulatorInputProcessing.cpp \
    $$SIM/core/SocReference.cpp \
    $$SIM/core/TimeTable.cpp \
    $$SIM/core/VoltageEstimator.cpp \
    $$SIM/core/MeasurementFile.cpp \
    $$SIM/core/MeasuredAlgoRunner.cpp \
    $$SIM/ui/SimulatorWindow.cpp \
    $$SIM/ui/DockTitleBar.cpp \
    $$SIM/ui/LogConsole.cpp \
    $$SIM/ui/SimPlot.cpp

HEADERS += \
    $$SIM/core/Algo.h \
    $$SIM/core/AlgoRegistry.h \
    $$SIM/core/UserAlgos/user_algos.h \
    $$SIM/core/BatteryCurrentGenerator.h \
    $$SIM/core/BatteryModel.h \
    $$SIM/core/NoiseGenerator.h \
    $$SIM/core/PlatformCurrent.h \
    $$SIM/core/SimulatorContainer.h \
    $$SIM/core/SimulatorInputProcessing.h \
    $$SIM/core/SimulatorTypes.h \
    $$SIM/core/SocReference.h \
    $$SIM/core/TimeTable.h \
    $$SIM/core/VoltageEstimator.h \
    $$SIM/core/MeasurementFile.h \
    $$SIM/core/MeasuredAlgoRunner.h \
    $$SIM/ui/SimulatorWindow.h \
    $$SIM/ui/DockTitleBar.h \
    $$SIM/ui/LogConsole.h \
    $$SIM/ui/SimPlot.h

RESOURCES += $$SIM/resources/simulator.qrc
