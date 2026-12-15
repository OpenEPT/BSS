#ifndef ALGO_H
#define ALGO_H

#include <QObject>
#include <QVector>
// Algo prebuilt library headers (libs/include/algo is on INCLUDEPATH, see OpenEPT.pro)
#include "Core/methods/k0/kalman0.h"
#include "Core/methods/k2/kalman.h"
#include "Core/methods/adaptive/adaptive.h"
#include "Core/methods/cc/coulomb_counter.h"
#include "SimulatorTypes.h"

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
    explicit Algo(algoType_e initialTimingAlgo, const algoConfig_t &config, QObject *parent = nullptr);

    void setDynamics(const QVector<algoDynamicsEntry_t> &dynamics);
    void setEstimatorAlgo(algoType_e algo) { estimatorAlgo = algo; }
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

    // Adaptive only: what ran in the current step (ALGO_TYPE_ADAPTIVE_CC / _CC_K0 / _CC_K2),
    // ALGO_TYPE_ADAPTIVE when the adaptive method did not run in this step.
    algoType_e getAdaptiveStepAlgo() const { return adaptiveStepAlgo; }
    // Adaptive only: active Kalman (ALGO_TYPE_K0 / ALGO_TYPE_K2) after the step.
    algoType_e getAdaptiveActiveKalman() const
    { return adaptive.selected_kalman == 1 ? ALGO_TYPE_K0 : ALGO_TYPE_K2; }

public slots:
    void onPlatformCurrentReady(double currentA);
    void onVoltageEstimatorDone(double vBat, float iSys, float iPlatform, float iBat, float soc);
    void onAlgoDurationReady(int durationUs);

signals:
    void requestPlatformCurrent();
    void algoExecutionStarted(algoType_e algo);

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

    // BUG-2: two different algos - the duration comes from the flags file
    // ("Exe" column), the estimator that runs is the one selected by the user.
    algoType_e initialTimingAlgo;                // timingAlgo after reset()
    algoType_e timingAlgo;                       // sent to TimeTable for the duration
    algoType_e estimatorAlgo = ALGO_TYPE_CC;     // runs in processingUser()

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

    // ── User algorithm ───────────────────────────────────────────────────────
    double  socOutput = 1.0;
    kalman0_t         k0;
    kalman_t          k2;
    coulomb_counter_t cc;

    // Adaptive method (Core/methods/adaptive/adaptive.c, Step API)
    adaptive_estimator_t adaptive;
    algoType_e        adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE;
};

#endif // ALGO_H
