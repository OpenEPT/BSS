QT       += core gui opengl concurrent
QT       += network
QT       += concurrent

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets printsupport

CONFIG += c++17
#DEFINES += QCUSTOMPLOT_USE_OPENGL
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
unix:!macx {
    LIBS     += $$PWD/../libs/linux/libfftw3.a
}
win32 {
    LIBS     += "../libs/win/libfftw3-3.lib"
    LIBS     += -lws2_32
}

# Algo submodule (OpenEPT/Algo, feature/cmake layout). Library headers include
# each other relative to Source/ (e.g. "Parameters/core/k0/k0_config.h").
ALGO = AlgoLibrary/Source
INCLUDEPATH += $$PWD/$$ALGO

SOURCES += \
    Chart/qcustomplot.cpp \
    Links/controllink.cpp \
    Links/edlink.cpp \
    Links/statuslink.cpp \
    Links/streamlink.cpp \
    Processing/Simulator/Algo.cpp \
    Processing/Simulator/BatteryCurrentGenerator.cpp \
    Processing/Simulator/BatteryModel.cpp \
    Processing/Simulator/NoiseGenerator.cpp \
    Processing/Simulator/PlatformCurrent.cpp \
    Processing/Simulator/SimulatorContainer.cpp \
    Processing/Simulator/SimulatorInputProcessing.cpp \
    Processing/Simulator/SocReference.cpp \
    Processing/Simulator/TimeTable.cpp \
    Processing/Simulator/VoltageEstimator.cpp \
    Processing/calibrationdata.cpp \
    Processing/charginganalysis.cpp \
    Processing/dataprocessing.cpp \
    Processing/epprocessing.cpp \
    Processing/fileprocessing.cpp \
    Utility/log.cpp \
    Windows/AddDevice/adddevicewnd.cpp \
    Windows/Console/consolewnd.cpp \
    Windows/DataAnalyzer/dataanalyzer.cpp \
    Windows/Device/advanceconfigurationwnd.cpp \
    Windows/Device/calibrationwnd.cpp \
    Windows/Device/datastatistics.cpp \
    Windows/Device/devicewnd.cpp \
    Windows/Device/energycontrolwnd.cpp \
    Windows/Plot/plot.cpp \
    Windows/Simulator/SimulatorWindow.cpp \
    Windows/Simulator/DockTitleBar.cpp \
    Windows/Simulator/LogConsole.cpp \
    Windows/WSSelection/selectworkspace.cpp \
    $$ALGO/Core/bsalgo.c \
    $$ALGO/Core/methods/cc/coulomb_counter.c \
    $$ALGO/Core/methods/k0/kalman0.c \
    $$ALGO/Core/methods/k2/kalman.c \
    #$$ALGO/Core/methods/k2/kalman_v2.c \ #OPTIMIZED pairing, use with matrix_v2.c
    $$ALGO/Core/methods/adaptive/adaptive.c \
    $$ALGO/Core/methods/adaptive/load_profiler.c \
    $$ALGO/Core/operations/Matrix/matrix.c \
    #$$ALGO/Core/operations/Matrix/matrix_v2.c \ #OPTIMIZED pairing, use with kalman_v2.c
    $$ALGO/Core/operations/Poly/poly.c \
    $$ALGO/Parameters/parameters_management.c \
    $$ALGO/Parameters/battery/batteryparam.c \
    $$ALGO/Parameters/battery/cells/cell_457mah.c \
    $$ALGO/Parameters/core/cc/configs/cc_config1.c \
    $$ALGO/Parameters/core/k0/configs/k0_config1.c \
    $$ALGO/Parameters/core/k0/configs/k0_config2.c \
    $$ALGO/Parameters/core/k2/configs/k2_config1.c \
    $$ALGO/Parameters/core/k2/configs/k2_config2.c \
    $$ALGO/Parameters/core/adaptive/configs/adaptive_config1.c \
    $$ALGO/Platform/Profiler/profiler.c \
    device.cpp \
    devicecontainer.cpp \
    main.cpp \
    openept.cpp

HEADERS += \
    Chart/qcustomplot.h \
    Links/controllink.h \
    Links/edlink.h \
    Links/statuslink.h \
    Links/streamlink.h \
    Processing/Simulator/Algo.h \
    Processing/Simulator/BatteryCurrentGenerator.h \
    Processing/Simulator/BatteryModel.h \
    Processing/Simulator/NoiseGenerator.h \
    Processing/Simulator/PlatformCurrent.h \
    Processing/Simulator/SimulatorContainer.h \
    Processing/Simulator/SimulatorInputProcessing.h \
    Processing/Simulator/SocReference.h \
    Processing/Simulator/TimeTable.h \
    Processing/Simulator/VoltageEstimator.h \
    Processing/calibrationdata.h \
    Processing/charginganalysis.h \
    Processing/dataprocessing.h \
    Processing/epprocessing.h \
    Processing/fftw/fftw3.h \
    Processing/fileprocessing.h \
    Utility/log.h \
    Windows/AddDevice/adddevicewnd.h \
    Windows/Console/consolewnd.h \
    Windows/DataAnalyzer/dataanalyzer.h \
    Windows/Device/advanceconfigurationwnd.h \
    Windows/Device/calibrationwnd.h \
    Windows/Device/datastatistics.h \
    Windows/Device/devicewnd.h \
    Windows/Device/energycontrolwnd.h \
    Windows/Plot/plot.h \
    Windows/Simulator/SimulatorWindow.h \
    Windows/Simulator/DockTitleBar.h \
    Windows/Simulator/LogConsole.h \
    Windows/WSSelection/selectworkspace.h \
    $$ALGO/Core/bsalgo.h \
    $$ALGO/Core/methods/cc/coulomb_counter.h \
    $$ALGO/Core/methods/k0/kalman0.h \
    $$ALGO/Core/methods/k2/kalman.h \
    $$ALGO/Core/methods/adaptive/adaptive.h \
    $$ALGO/Core/methods/adaptive/load_profiler.h \
    $$ALGO/Core/operations/Matrix/matrix_v2_inline.h \
    $$ALGO/Core/operations/Matrix/matrix_types.h \
    $$ALGO/Core/operations/Matrix/matrix.h \
    $$ALGO/Core/operations/Matrix/matrix_v2.h \
    $$ALGO/Core/operations/Poly/poly.h \
    $$ALGO/Parameters/parameters_management.h \
    $$ALGO/Parameters/battery/batteryparam.h \
    $$ALGO/Parameters/battery/cells/cell_457mah.h \
    $$ALGO/Parameters/core/cc/cc_config.h \
    $$ALGO/Parameters/core/k0/k0_config.h \
    $$ALGO/Parameters/core/k2/k2_config.h \
    $$ALGO/Parameters/core/adaptive/adaptive_config.h \
    $$ALGO/Parameters/other/other_parameters.h \
    $$ALGO/Platform/Profiler/profiler.h \
    device.h \
    devicecontainer.h \
    openept.h

FORMS += \
    Windows/AddDevice/adddevicewnd.ui \
    Windows/Console/consolewnd.ui \
    Windows/DataAnalyzer/dataanalyzer.ui \
    Windows/Device/advanceconfigurationwnd.ui \
    Windows/Device/calibrationwnd.ui \
    Windows/Device/datastatistics.ui \
    Windows/Device/devicewnd.ui \
    Windows/Device/energycontrolwnd.ui \
    Windows/WSSelection/selectworkspace.ui \
    openept.ui

RC_FILE = appicon.rc

QTPLUGIN += qjpeg
# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resource.qrc

win32 {
    DLL_SRC = $$absolute_path(../libs/win/libfftw3-3.dll)
    DLL_SRC = $$replace(DLL_SRC, /, \\)

    DLL_BASE_DST = $$OUT_PWD

    CONFIG(debug, debug|release) {
        DLL_DST_DIR = $$DLL_BASE_DST\\debug
    } else {
        DLL_DST_DIR = $$DLL_BASE_DST\\release
    }

    QMAKE_POST_LINK += powershell -Command \"Copy-Item -Path '$$DLL_SRC' -Destination '$$DLL_DST_DIR'\"

    message("Post-build copy: $$DLL_SRC -> $$DLL_DST_DIR")
}
