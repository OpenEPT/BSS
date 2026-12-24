#ifndef SIMULATORCONTAINER_H
#define SIMULATORCONTAINER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <memory>
#include "core/SimulatorTypes.h"
#include "core/input/SimulatorInputProcessing.h"
#include "core/input/NoiseGenerator.h"
#include "core/battery/SocReference.h"
#include "core/battery/BatteryModel.h"
#include "core/platform/PlatformCurrent.h"
#include "core/platform/TimeTable.h"
#include "core/algo/Algo.h"
#include "core/platform/BatteryCurrentGenerator.h"
#include "core/battery/VoltageEstimator.h"

/*******************************************************************************
 * SimulatorContainer - one complete simulation (one algo on one platform).
 *
 * Data flow of one step():
 *   input current + noise -> BatteryCurrentGenerator (asks Algo for the flag)
 *     -> VoltageEstimator (BatteryModel) -> Algo processing/post-processing
 *     -> output CSV row + stepValues
 ******************************************************************************/
class SimulatorContainer : public QObject
{
    Q_OBJECT

public:
    explicit SimulatorContainer(algoId_t       algoId,
                                platformType_e platform,
                                QObject       *parent = nullptr);

    bool loadFiles();
    // Opens (truncates) a new output CSV; call before running the simulation
    bool startOutput(const QString &path) { outputFilePath = path; return openOutputFile(); }
    void step();
    void reset(double initialSoc);
    bool isFinished() const;

    // ── Setters ──────────────────────────────────────────────────────────────
    void setCurrentPath (const QString &path) { currentFilePath = path; }
    void setParamsPath  (const QString &path) { paramsFilePath  = path; }
    void setOcvPolyPath (const QString &path) { ocvPolyFilePath = path; }
    void setOcvSocPath  (const QString &path) { ocvSocFilePath  = path; }
    void setNoisePath   (const QString &path) { noiseFilePath   = path; }
    void setFlagsPath   (const QString &path) { flagsFilePath   = path; }
    void setOutputPath  (const QString &path) { outputFilePath  = path; }
    void setOfflineMode (bool offline)        { offlineMode     = offline; }
    // ALGO_PERIOD_FIXED: the algorithm runs every fixedPeriod samples, no flags file needed
    void setPeriodMode  (algoPeriodMode_e mode, int fixedPeriod) { periodMode = mode; fixedPeriodSamples = fixedPeriod; }
    void setPlatform    (platformType_e platform) { platformCurrent->setPlatform(platform); }
    void setSelectedAlgo(algoId_t id)             { selectedAlgo = id; }
    // Capacity of the simulated battery (model + reference SoC) and the one the
    // algorithm is told (default: the same). Only the capacity changes: OCV and
    // R/C still come from the parameter files.
    void setBatteryCapacityMah(double mAh) {
        batteryCapacityMah = mAh;
        batteryModel.setCapacityMah(mAh);
        systemSocReference.setCapacityMah(mAh);
    }
    void setAlgoCapacityMah(double mAh) { algoCapacityMah = mAh; }
    // The algorithm starts at the battery SoC + offset [0..1] (wrong initial SoC)
    void setAlgoSocOffset(double offset) { algoSocOffset = offset; }

    // ── Getters ──────────────────────────────────────────────────────────────
    float                         getTimeS()           const { return timeS; }
    const simulationStepValues_t &getStepValues()      const { return stepValues; }
    int                           getNumberOfSamples() const { return input.getNumberOfSamples(); }

signals:
    // Emitted every step in online mode only
    void dataSample(float timeS, double vBat, float iSys, float iPlatform,
                    float iBat, float socPct, float socSystemPct);
    // Before each input file is loaded (step 0..stepCount-1); may come from a worker thread
    void loadProgress(int step, int stepCount, const QString &what);   // e.g. "Current: x.csv"
    void loadError(const QString &message);
    void loadSuccess();

private:
    bool openOutputFile();
    void writeOutputRow(currentFlag_e flag, float iBat, double vBat, float iPlatform,
                        float socSystemPct, float socBatteryPct,
                        double chargeBattery, double chargeSystem, double chargeAlgo);

    // ── Modules ──────────────────────────────────────────────────────────────
    SimulatorInput           input;
    NoiseGenerator           noiseGenerator{input};
    SocReference             systemSocReference;   // SoC from the system current only
    BatteryModel             batteryModel;
    PlatformCurrent         *platformCurrent;
    TimeTable               *timeTable;
    Algo                    *algo;
    BatteryCurrentGenerator *batteryCurrentGenerator;
    VoltageEstimator        *voltageEstimator;

    // ── Files ────────────────────────────────────────────────────────────────
    QString currentFilePath;
    QString paramsFilePath;
    QString ocvPolyFilePath;
    QString ocvSocFilePath;
    QString noiseFilePath;
    QString flagsFilePath;
    QString outputFilePath = "/home/filip/Projects/Master/Output/output.csv";

    std::unique_ptr<QFile>       outputFile;
    std::unique_ptr<QTextStream> outputStream;   // null if the output file could not be opened

    // ── Battery ──────────────────────────────────────────────────────────────
    double batteryCapacityMah = BATTERY_CAPACITY_MAH;
    double algoCapacityMah    = 0.0;   // <= 0: same as batteryCapacityMah
    double algoSocOffset      = 0.0;   // [0..1] added to the initial SoC of the algorithm

    // ── State ────────────────────────────────────────────────────────────────
    algoId_t               selectedAlgo = 0;
    bool                   offlineMode  = false;
    algoPeriodMode_e       periodMode   = ALGO_PERIOD_FROM_FILE;
    int                    fixedPeriodSamples = 100;
    int                    sampleIndex  = 0;
    float                  timeS        = 0.0f;
    electricCharges_t      charges;      // running sums, cleared by reset()
    simulationStepValues_t stepValues;   // snapshot of the last step
};

#endif // SIMULATORCONTAINER_H
