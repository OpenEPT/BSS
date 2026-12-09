#ifndef TIMETABLE_H
#define TIMETABLE_H

#include <QObject>
#include "SimulatorTypes.h"

/*******************************************************************************
 * TimeTable - execution time model of the algorithm phases.
 *
 * Total duration = pre-processing + processing + post-processing,
 * each phase split into a system and a user part. All times are in [us].
 ******************************************************************************/
class TimeTable : public QObject
{
    Q_OBJECT

public:
    explicit TimeTable(algoType_e initialAlgo, QObject *parent = nullptr);

    static int processingSystemTimeUs(algoType_e algo);
    static int totalDurationUs(algoType_e algo);

    algoType_e getLastAlgo() const { return lastAlgo; }

public slots:
    void onAlgoExecutionStarted(algoType_e algo);

signals:
    void algoDurationReady(int durationUs);

private:
    static constexpr int PREPROCESSING_SYSTEM_TIME_US  = 0;
    static constexpr int PREPROCESSING_USER_TIME_US    = 0;
    static constexpr int PROCESSING_USER_TIME_US       = 0;
    static constexpr int POSTPROCESSING_SYSTEM_TIME_US = 0;
    static constexpr int POSTPROCESSING_USER_TIME_US   = 0;

    algoType_e lastAlgo;   // Algo of the last execution (written to the output CSV)
};

#endif // TIMETABLE_H
