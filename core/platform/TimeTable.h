#ifndef TIMETABLE_H
#define TIMETABLE_H

#include <QObject>
#include <QString>
#include "core/SimulatorTypes.h"

/*******************************************************************************
 * TimeTable - execution time model of the algorithm phases.
 *
 * Total duration = pre-processing + processing + post-processing,
 * each phase split into a system and a user part. All times are in [us].
 * The processing time of the algorithm is reported by the algorithm itself
 * (openept_algo_output_t::exec_time_us).
 ******************************************************************************/
class TimeTable : public QObject
{
    Q_OBJECT

public:
    explicit TimeTable(const QString &initialName, QObject *parent = nullptr);

    static int totalDurationUs(int algoExecTimeUs);

    // Last execution (written to the output CSV)
    const QString &getLastName() const       { return lastName; }
    int            getLastDurationUs() const { return totalDurationUs(lastExecTimeUs); }
    void           reset(const QString &initialName) { lastName = initialName; lastExecTimeUs = 0; }

public slots:
    void onAlgoExecutionStarted(const QString &levelName, int execTimeUs);

signals:
    void algoDurationReady(int durationUs);

private:
    static constexpr int PREPROCESSING_SYSTEM_TIME_US  = 0;
    static constexpr int PREPROCESSING_USER_TIME_US    = 0;
    static constexpr int PROCESSING_USER_TIME_US       = 0;
    static constexpr int POSTPROCESSING_SYSTEM_TIME_US = 0;
    static constexpr int POSTPROCESSING_USER_TIME_US   = 0;

    QString lastName;            // execution level name of the last execution
    int     lastExecTimeUs = 0;  // [us] reported by the algorithm
};

#endif // TIMETABLE_H
