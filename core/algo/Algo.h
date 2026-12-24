#ifndef ALGO_H
#define ALGO_H

#include <QObject>
#include <QVector>
#include "core/algo/AlgoRegistry.h"
#include "core/SimulatorTypes.h"

/*******************************************************************************
 * Algo - SoC estimation algorithm with its execution scheduling.
 *
 * Every simulation step runs three phases, each split into a "system" part
 * (scheduling, timing, platform current) and a "user" part (the estimator):
 *
 *   preProcessing()   called by BatteryCurrentGenerator, decides the flag
 *   processing()      called when the voltage estimator is done
 *   postProcessing()  called at the end of processing()
 *
 * Execution cycle:
 *   P flag (rising edge) -> latch the cycle, request platform current
 *   processing           -> ask TimeTable for the duration of the algo
 *   postProcessing       -> after cyclesPerExecution steps release the latch
 ******************************************************************************/
class Algo : public QObject
{
    Q_OBJECT

public:
    explicit Algo(const algoConfig_t &config, QObject *parent = nullptr);
    ~Algo() override;

    void setDynamics(const QVector<algoDynamicsEntry_t> &dynamics);
    void setPeriodMode(algoPeriodMode_e mode, int fixedPeriod)
    { config.periodMode = mode; config.fixedPeriod = fixedPeriod > 0 ? fixedPeriod : 1; }
    // Algorithm that runs in processingUser(): index in AlgoRegistry, created
    // with the battery parameters of the shared parameter base
    void setEstimatorAlgo(algoId_t id, const openept_algo_params_t &params);
    void reset(float initialSoc = 1.0f);
    // Sensor errors for the next processing step (see SENSOR_* in SimulatorTypes.h)
    void setMeasurementNoise(const noiseSample_t &n) { measNoise = n; }

    algoCurrentInfo_t preProcessing();

    double getAlgoChargeMah() const { return algoChargeMah; }
    // Platform current of the previous step, averaged over the 10 ms sample:
    // current * execution time / 10 ms (the MCU is busy only for that part of the step)
    float  getPlatformAvgCurrent() const { return platformAvgA; }
    float  getPlatformCurrent() const    { return platformA; }
    float  getSocOutput()     const { return socOutput; }

    // Execution level the algorithm reported in the current step, -1 if it did not run
    int    getStepLevel()     const { return stepLevel; }

public slots:
    void onPlatformCurrentReady(double currentA);
    void onVoltageEstimatorDone(double vBat, float iSys, float iPlatform, float iBat, float soc);
    void onAlgoDurationReady(int durationUs);

signals:
    void requestPlatformCurrent();
    // levelName / execTimeUs: what the algorithm reported for this execution
    void algoExecutionStarted(const QString &levelName, int execTimeUs);

private:
    noiseSample_t measNoise{0.0f, 0.0f};
    double iMeasSum   = 0.0;     // [A] measured current summed since the last run
    int    iMeasCount = 0;
    float  platformAvgA = 0.0f;  // [A] platform current averaged over the last 10 ms step (-> battery)
    float  platformA    = 0.0f;  // [A] platform current in the last step: the platform's current
                                 //     (ESP32, STM32, ...) in every step the algo runs, else 0 (-> plot/CSV)
    void processing(double vBat, double iBat);
    void postProcessing();

    // System part
    algoCurrentInfo_t preProcessingSystem();
    void              processingSystem();
    void              postProcessingSystem();
    void              updateFlags();
    algoCurrentInfo_t publishCurrentInfo(currentFlag_e flag);

    // User part
    void preProcessingUser()  {}
    void processingUser(double vBat, float iBat);
    void postProcessingUser() {}

    // ── Configuration ────────────────────────────────────────────────────────
    algoConfig_t                 config;
    QVector<algoDynamicsEntry_t> dynamics;
    int                          dynamicsIndex      = 0;
    int                          fixedPeriodCounter = 0;

    // The duration of an execution is reported by the algorithm itself
    // (openept_algo_output_t::exec_time_us), the "Exe" column is not used.
    QString lastLevelName;                       // sent to TimeTable
    int     lastExecTimeUs = 0;                  // [us] sent to TimeTable

    // ── Flags ────────────────────────────────────────────────────────────────
    currentFlag_e     currentFlag  = CURRENT_FLAG_N;
    currentFlag_e     previousFlag = CURRENT_FLAG_N;
    algoCurrentInfo_t currentInfo;

    // ── Execution cycle ──────────────────────────────────────────────────────
    bool  cycleLatched                = false;  // execution in progress, output stays P
    bool  processingRequested         = false;  // set on P rising edge
    bool  voltageReady                = false;  // set by the voltage estimator
    bool  requestDurationOnProcessing = false;
    bool  resetPeriodOnNextCycle      = false;
    int   cycleCounter                = 0;      // steps since the cycle started
    int   cyclesPerExecution          = 0;      // steps one execution lasts
    int   algoPeriod                  = 1;      // [samples] between two executions
    float algoDurationS               = 0.0f;   // [s] duration of the current execution
    double algoChargeMah              = 0.0;    // [mAh] charge consumed by the platform

    // ── User algorithm (opaque, from AlgoRegistry) ───────────────────────────
    const openept_algo_desc_t *estimator      = nullptr;
    void                      *estimatorState = nullptr;
    double                     socOutput      = 1.0;
    int                        stepLevel      = -1;
};

#endif // ALGO_H
