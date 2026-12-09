#include "BatteryCurrentGenerator.h"
#include "Algo.h"

BatteryCurrentGenerator::BatteryCurrentGenerator(QObject *parent)
    : QObject(parent)
{
}

void BatteryCurrentGenerator::step(double iSys)
{
    algoCurrentInfo_t info = algo->preProcessing();

    outputFlag    = info.flag;
    currents.iSys = iSys;

    // The MCU runs the algorithm only for its execution time (10 us .. 5 ms), not
    // for the whole 10 ms step: the battery gets the platform current averaged over
    // the step, so its charge equals ElectricChargeAlgo. It comes from the previous
    // step because the duration (adaptive: CC, CC+K0 or CC+K2) is known only after
    // the algorithm ran; the 10 ms delay does not matter for the SoC.
    currents.iPlatform = algo->getPlatformAvgCurrent();
    currents.iBat      = PLATFORM_CURRENT_IN_BATTERY ? currents.iSys + currents.iPlatform
                                                     : currents.iSys;

    // -> VoltageEstimator
    emit batteryCurrentReady(currents.iSys, currents.iPlatform, currents.iBat, SAMPLE_PERIOD_S);
}
