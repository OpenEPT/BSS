#include "core/platform/TimeTable.h"

TimeTable::TimeTable(const QString &initialName, QObject *parent)
    : QObject(parent)
    , lastName(initialName)
{
}

int TimeTable::totalDurationUs(int algoExecTimeUs)
{
    return PREPROCESSING_SYSTEM_TIME_US
         + PREPROCESSING_USER_TIME_US
         + algoExecTimeUs
         + PROCESSING_USER_TIME_US
         + POSTPROCESSING_SYSTEM_TIME_US
         + POSTPROCESSING_USER_TIME_US;
}

void TimeTable::onAlgoExecutionStarted(const QString &levelName, int execTimeUs)
{
    lastName       = levelName;
    lastExecTimeUs = execTimeUs;
    emit algoDurationReady(totalDurationUs(execTimeUs));
}
