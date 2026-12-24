#include "core/platform/BatteryCurrentGenerator.h"
#include "core/algo/Algo.h"

BatteryCurrentGenerator::BatteryCurrentGenerator(QObject *parent)
    : QObject(parent)
{
}

void BatteryCurrentGenerator::step(double iSys)
{
    algoCurrentInfo_t info = algo->preProcessing();

    outputFlag    = info.flag;
    currents.iSys = iSys;

    // iPlatform (plot/CSV): the platform's current (depends only on the platform)
    // in every step the algorithm runs, 0 otherwise.
    // iBat: the MCU runs the algorithm only for its execution time (10 us .. 5 ms), not
    // for the whole 10 ms step, so the battery gets the platform current averaged over
    // the step and its charge equals ElectricChargeAlgo. Both come from the previous
    // step because the duration (adaptive: CC, CC+K0 or CC+K2) is known only after
    // the algorithm ran; the 10 ms delay does not matter for the SoC.
    currents.iPlatform = algo->getPlatformCurrent();
    currents.iBat      = PLATFORM_CURRENT_IN_BATTERY ? currents.iSys + algo->getPlatformAvgCurrent()
                                                     : currents.iSys;

    // -> VoltageEstimator
    emit batteryCurrentReady(currents.iSys, currents.iPlatform, currents.iBat, SAMPLE_PERIOD_S);
}
