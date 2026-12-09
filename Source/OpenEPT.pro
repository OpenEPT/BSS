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
    AlgoLibrary/Core/CoulombCounter/coulomb_counter.c \
    AlgoLibrary/Core/Kalman/kalman.c \
    AlgoLibrary/Core/Kalman/kalman0.c \
    #AlgoLibrary/Core/Kalman/kalman_v2.c \
    AlgoLibrary/Core/Adaptive/adaptive.c \
    AlgoLibrary/Core/Adaptive/load_profiler.c \
    AlgoLibrary/ComplexOperations/Matrix/matrix.c \
    #AlgoLibrary/ComplexOperations/Matrix/matrix_v2.c \ #Just matrix.c
    AlgoLibrary/ComplexOperations/Poly/poly.c \
    AlgoLibrary/Parameters/battery_parameters.c \
    AlgoLibrary/Parameters/core_parameters.c \
    AlgoLibrary/Parameters/parameters_management.c \
    AlgoLibrary/Platform/Profiler/profiler.c \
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
    AlgoLibrary/Core/CoulombCounter/coulomb_counter.h \
    AlgoLibrary/Core/Kalman/kalman.h \
    AlgoLibrary/Core/Kalman/kalman0.h \
    AlgoLibrary/Core/Adaptive/adaptive.h \
    AlgoLibrary/Core/Adaptive/load_profiler.h \
    AlgoLibrary/ComplexOperations/Matrix/matrix_v2_inline.h \
    AlgoLibrary/ComplexOperations/Matrix/matrix_types.h \
    AlgoLibrary/ComplexOperations/Matrix/matrix.h \
    #AlgoLibrary/ComplexOperations/Matrix/matrix_v2.h \ #Just matrix.h
    AlgoLibrary/ComplexOperations/Poly/poly.h \
    AlgoLibrary/Parameters/battery_parameters.h \
    AlgoLibrary/Parameters/core_parameters.h \
    AlgoLibrary/Parameters/other_parameters.h \
    AlgoLibrary/Parameters/parameters_management.h \
    AlgoLibrary/Platform/Profiler/profiler.h \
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
