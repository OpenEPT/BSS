# ─────────────────────────────────────────────────────────────────────────────
# Battery Software Simulator (BSS) - the simulator as a qmake module
#
# The one list of the simulator's files. Used by
#   - standalone/BSS.pro           the simulator as its own program
#   - the OpenEPT GUI              BSS is the git submodule Source/Simulator,
#                                  OpenEPT.pro does include(Simulator/simulator.pri)
#
# The includer provides QCustomPlot ("Chart/qcustomplot.h" on its include
# path and qcustomplot.cpp in its SOURCES): the GUI has its own, the
# standalone build uses standalone/Chart.
#
# A new simulator file is added here only; the GUI picks it up when its
# submodule is moved.
# ─────────────────────────────────────────────────────────────────────────────

QT += widgets printsupport concurrent opengl
CONFIG += c++17

DEFINES     += OPENEPT_SIMULATOR
INCLUDEPATH += $$PWD/Source $$PWD/libs/include/algo
DEPENDPATH  += $$PWD/Source $$PWD/libs/include/algo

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

SIM = $$PWD/Source

SOURCES += \
    $$SIM/Processing/Simulator/Algo.cpp \
    $$SIM/Processing/Simulator/AlgoRegistry.cpp \
    $$SIM/Processing/Simulator/UserAlgos/user_algos.c \
    $$SIM/Processing/Simulator/UserAlgos/example_cc.c \
    $$SIM/Processing/Simulator/BatteryCurrentGenerator.cpp \
    $$SIM/Processing/Simulator/BatteryModel.cpp \
    $$SIM/Processing/Simulator/NoiseGenerator.cpp \
    $$SIM/Processing/Simulator/PlatformCurrent.cpp \
    $$SIM/Processing/Simulator/SimulatorContainer.cpp \
    $$SIM/Processing/Simulator/SimulatorInputProcessing.cpp \
    $$SIM/Processing/Simulator/SocReference.cpp \
    $$SIM/Processing/Simulator/TimeTable.cpp \
    $$SIM/Processing/Simulator/VoltageEstimator.cpp \
    $$SIM/Processing/Simulator/MeasurementFile.cpp \
    $$SIM/Processing/Simulator/MeasuredAlgoRunner.cpp \
    $$SIM/Windows/Simulator/SimulatorWindow.cpp \
    $$SIM/Windows/Simulator/DockTitleBar.cpp \
    $$SIM/Windows/Simulator/LogConsole.cpp \
    $$SIM/Windows/Simulator/SimPlot.cpp

HEADERS += \
    $$SIM/Processing/Simulator/Algo.h \
    $$SIM/Processing/Simulator/AlgoRegistry.h \
    $$SIM/Processing/Simulator/UserAlgos/user_algos.h \
    $$SIM/Processing/Simulator/BatteryCurrentGenerator.h \
    $$SIM/Processing/Simulator/BatteryModel.h \
    $$SIM/Processing/Simulator/NoiseGenerator.h \
    $$SIM/Processing/Simulator/PlatformCurrent.h \
    $$SIM/Processing/Simulator/SimulatorContainer.h \
    $$SIM/Processing/Simulator/SimulatorInputProcessing.h \
    $$SIM/Processing/Simulator/SimulatorTypes.h \
    $$SIM/Processing/Simulator/SocReference.h \
    $$SIM/Processing/Simulator/TimeTable.h \
    $$SIM/Processing/Simulator/VoltageEstimator.h \
    $$SIM/Processing/Simulator/MeasurementFile.h \
    $$SIM/Processing/Simulator/MeasuredAlgoRunner.h \
    $$SIM/Windows/Simulator/SimulatorWindow.h \
    $$SIM/Windows/Simulator/DockTitleBar.h \
    $$SIM/Windows/Simulator/LogConsole.h \
    $$SIM/Windows/Simulator/SimPlot.h

RESOURCES += $$SIM/simulator.qrc
