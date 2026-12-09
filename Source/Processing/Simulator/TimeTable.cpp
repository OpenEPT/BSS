#include "TimeTable.h"

TimeTable::TimeTable(algoType_e initialAlgo, QObject *parent)
    : QObject(parent)
    , lastAlgo(initialAlgo)
{
}

int TimeTable::processingSystemTimeUs(algoType_e algo)
{
    // Adaptive: CC always runs, K0/K2 only when CC asks for it
    switch (algo) {
    case ALGO_TYPE_ADAPTIVE:
    case ALGO_TYPE_ADAPTIVE_CC:    return 10;           // CC
    case ALGO_TYPE_ADAPTIVE_CC_K0: return 10 + 1500;    // CC + K0
    case ALGO_TYPE_ADAPTIVE_CC_K2: return 10 + 5000;    // CC + K2
    default: break;
    }
    switch (algoEstimatorOf(algo)) {
    case ALGO_TYPE_K0: return 1500;   // 1.5 ms
    case ALGO_TYPE_K2: return 5000;   // 5 ms
    case ALGO_TYPE_CC:                // 10 us (negligible)
    default:           return 10;
    }
}

int TimeTable::totalDurationUs(algoType_e algo)
{
    return PREPROCESSING_SYSTEM_TIME_US
         + PREPROCESSING_USER_TIME_US
         + processingSystemTimeUs(algo)
         + PROCESSING_USER_TIME_US
         + POSTPROCESSING_SYSTEM_TIME_US
         + POSTPROCESSING_USER_TIME_US;
}

void TimeTable::onAlgoExecutionStarted(algoType_e algo)
{
    lastAlgo = algo;
    emit algoDurationReady(totalDurationUs(algo));
}
