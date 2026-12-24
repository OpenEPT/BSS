#ifndef MEASUREDALGORUNNER_H
#define MEASUREDALGORUNNER_H

#include <QObject>
#include <QStringList>
#include <QVector>
#include "core/algo/AlgoRegistry.h"
#include "core/input/SimulatorInputProcessing.h"

/*******************************************************************************
 * MeasuredAlgoRunner - runs SoC algorithms on MEASURED voltage and current.
 *
 * This is the algorithm block of the simulator without the simulated parts
 * (current generator, battery model, voltage estimator): the samples come from
 * outside, either from a file (MeasurementFile) or live from an OpenEPT device.
 *
 * Input: onVoltageCurrentSamples() has exactly the signature of
 * Device::sigVoltageCurrentSamplesReceived, in the same units
 * (voltage [V], current [mA], keys [ms]), so it can be connected straight to a
 * device:
 *     connect(device, &Device::sigVoltageCurrentSamplesReceived,
 *             runner, &MeasuredAlgoRunner::onVoltageCurrentSamples);
 * Samples whose key is not newer than the last one are ignored (a batch may
 * repeat old samples); when the keys start again from zero (acquisition
 * restarted) the time keeps running from where it stopped.
 *
 * Processing:
 *   1. samples are averaged into bins of binMs (default 10 ms, the sample
 *      period the algorithms and the BSS simulator use);
 *   2. every periodBins[a] bins algorithm a runs once with
 *        current_A     = current of the last bin
 *        current_avg_A = mean current since the previous run
 *        voltage_V     = voltage of the last bin
 *        dt_s          = periodBins[a] * binMs
 *      which is what Algo::processingUser() gives in the simulator.
 ******************************************************************************/
class MeasuredAlgoRunner : public QObject
{
    Q_OBJECT

public:
    struct config_t
    {
        QList<algoId_t> algos;                 // indices in AlgoRegistry
        QList<int>      periodBins;            // per algorithm: run every N bins (missing/<1 = 1)
        QString         parametersCsv;         // inputs/battery/parameters.csv ("" = built-in)
        QString         ocvPolyCsv;            // inputs/battery/ocv_poly_10.csv ("" = built-in)
        double          capacityMah  = 457.0;
        double          initialSoc   = 1.0;    // [0..1]
        QList<double>   capacitiesMah;         // per algorithm: capacity it is told (missing/<=0 = capacityMah)
        QList<double>   initialSocOffsets;     // per algorithm: added to initialSoc, [0..1] (missing = 0)
        double          binMs        = 10.0;   // [ms]
    };

    explicit MeasuredAlgoRunner(QObject *parent = nullptr);
    ~MeasuredAlgoRunner() override;

    // Creates the algorithms; false (and *error) if a battery file cannot be read
    bool configure(const config_t &config, QString *error = nullptr);
    // Restarts every algorithm from config.initialSoc and clears the time base
    void reset();

    QStringList algoNames() const;
    const config_t &getConfig() const { return config; }
    // Number of executions of algorithm a since the last reset
    int  executions(int a) const { return a >= 0 && a < instances.size() ? instances[a].executions : 0; }

public slots:
    void onVoltageCurrentSamples(QVector<double> voltage, QVector<double> current,
                                 QVector<double> voltageKeys, QVector<double> currentKeys);
    // Call when the next batch starts a new, unrelated record (e.g. a new file)
    void markDiscontinuity() { restartPending = true; }
    // Closes the bin in progress (end of a file); live input never needs it
    void flush();

signals:
    // One entry per closed bin of the last input batch.
    // socPct[a][k] / level[a][k]: algorithm a (order of config.algos) at timeS[k];
    // level is -1 where the algorithm did not run in that bin.
    void sigBins(QVector<double> timeS, QVector<double> voltageV, QVector<double> currentA,
                 QVector<QVector<double>> socPct, QVector<QVector<int>> level);

private:
    struct instance_t
    {
        const openept_algo_desc_t *desc  = nullptr;
        void                      *state = nullptr;
        double                     soc   = 1.0;
        double                     initialSoc = 1.0;   // [0..1] start of this algorithm
        int                        periodBins = 1;
        double                     periodSumI = 0.0;   // [A] summed since the last run
        int                        periodCnt  = 0;     // bins since the last run
        int                        executions = 0;
    };

    void destroyAll();
    void closeBin(double binEndMs);

    config_t               config;
    SimulatorInput         battery;
    QVector<instance_t>    instances;

    // time base
    bool   haveKey        = false;
    bool   restartPending = false;
    double lastKeyMs      = 0.0;    // last raw key accepted
    double keyOffsetMs    = 0.0;    // added after an acquisition restart
    double binStartMs     = 0.0;

    // current bin
    double binSumV = 0.0, binSumI = 0.0;
    int    binCount = 0;
    double lastBinV = 0.0, lastBinI = 0.0;   // [V], [A] value of the last closed bin

    // output of the current batch
    QVector<double>          outT, outV, outI;
    QVector<QVector<double>> outSoc;
    QVector<QVector<int>>    outLevel;
};

#endif // MEASUREDALGORUNNER_H
