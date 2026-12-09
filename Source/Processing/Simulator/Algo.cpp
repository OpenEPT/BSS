#include "Algo.h"

Algo::Algo(algoType_e initialTimingAlgo, const algoConfig_t &config, QObject *parent)
    : QObject(parent)
    , config(config)
    , initialTimingAlgo(initialTimingAlgo)
    , timingAlgo(initialTimingAlgo)
{
    // Placeholder start (1.0); every run calls reset(Initial SoC from the Config dialog)
    KALMAN0_Init(&k0);
    KALMAN_Init(&k2);
    COULOMB_COUNTER_Init(&cc, 1.0f);
    KALMAN_ADAPTIVE_Init(&adaptive, 1.0f);
}

void Algo::setDynamics(const QVector<algoDynamicsEntry_t> &dynamics)
{
    this->dynamics = dynamics;
    dynamicsIndex  = 0;
}

// Puts Algo back to the state of a fresh object; every estimator (CC, K0, K2,
// Adaptive) restarts from initialSoc. Stop -> Play reuses the same SimulatorContainer
// and Algo, so everything that a run changes must be reset here (was BUG-11).
void Algo::reset(float initialSoc)
{
    dynamicsIndex       = 0;
    fixedPeriodCounter  = 0;
    processingRequested = false;
    voltageReady        = false;
    socOutput           = initialSoc;
    iMeasSum            = 0.0;
    iMeasCount          = 0;
    platformAvgA        = 0.0f;
    platformA           = 0.0f;
    measNoise           = {0.0f, 0.0f};

    // Scheduling: flags, latch, period, platform charge
    timingAlgo                  = initialTimingAlgo;
    currentFlag                 = CURRENT_FLAG_N;
    previousFlag                = CURRENT_FLAG_N;
    currentInfo                 = algoCurrentInfo_t{};
    cycleLatched                = false;
    requestDurationOnProcessing = false;
    resetPeriodOnNextCycle      = false;
    cycleCounter                = 0;
    cyclesPerExecution          = 0;
    algoPeriod                  = 1;
    algoDurationS               = 0.0f;
    algoChargeMah               = 0.0;

    // CC
    COULOMB_COUNTER_Init(&cc, initialSoc);

    // K0 / K2: Init loads P, Q, R and x from Parameters/core_parameters.c (x = 1.0);
    // the SoC state is then set to the configured initial SoC
    KALMAN0_Init(&k0);
    k0.x = initialSoc;
    KALMAN_Init(&k2);
    k2.x.data[0][0] = initialSoc;

    // Adaptive (its own CC, K0 and K2)
    KALMAN_ADAPTIVE_Init(&adaptive, initialSoc);
    adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE;
}

/*******************************************************************************
 * Phases
 ******************************************************************************/
algoCurrentInfo_t Algo::preProcessing()
{
    algoCurrentInfo_t info = preProcessingSystem();
    preProcessingUser();
    return info;
}

void Algo::processing(double vBat, double iBat)
{
    const bool runUser = (currentFlag == CURRENT_FLAG_P);

    if (isAdaptiveAlgo(estimatorAlgo)) {
        // The adaptive method decides inside itself whether K0/K2 runs, so the
        // duration (timingAlgo) is known only after the user part.
        adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE;
        if (runUser)
            processingUser(vBat, iBat);
        processingSystem();
    } else {
        processingSystem();
        if (runUser)
            processingUser(vBat, iBat);
    }

    postProcessing();
}

void Algo::postProcessing()
{
    postProcessingSystem();
    postProcessingUser();
}

/*******************************************************************************
 * System part
 ******************************************************************************/

// Advances previousFlag/currentFlag by one sample
void Algo::updateFlags()
{
    if (config.periodMode == ALGO_PERIOD_FIXED) {
        previousFlag = currentFlag;

        fixedPeriodCounter++;
        if (fixedPeriodCounter >= config.fixedPeriod) {
            currentFlag        = CURRENT_FLAG_P;
            fixedPeriodCounter = 0;
        } else {
            currentFlag = CURRENT_FLAG_N;
        }
        return;
    }

    // ALGO_PERIOD_FROM_FILE: when the file is exhausted the flags stay as they are
    if (dynamicsIndex >= dynamics.size()) return;

    previousFlag = currentFlag;
    currentFlag  = dynamics[dynamicsIndex].flag;

    int algoIndex = dynamics[dynamicsIndex].algoIndex;
    if (currentFlag == CURRENT_FLAG_P && algoIndex > 0)
        timingAlgo = algoTypeFromFileIndex(algoIndex);
}

algoCurrentInfo_t Algo::publishCurrentInfo(currentFlag_e flag)
{
    currentInfo.flag  = flag;
    currentInfo.time += SAMPLE_PERIOD_S_F;
    return currentInfo;
}

algoCurrentInfo_t Algo::preProcessingSystem()
{
    updateFlags();

    // Cycle in progress: output stays P whatever the file says
    if (cycleLatched) {
        if (currentFlag != CURRENT_FLAG_P)
            algoPeriod++;

        requestDurationOnProcessing = false;
        return publishCurrentInfo(CURRENT_FLAG_P);
    }

    // Falling edge P -> not P
    if (currentFlag != CURRENT_FLAG_P && previousFlag == CURRENT_FLAG_P) {
        algoPeriod                  = 0;
        requestDurationOnProcessing = true;
        cycleLatched                = true;
        return publishCurrentInfo(currentFlag);
    }

    // Rising edge: start a new execution cycle
    if (currentFlag == CURRENT_FLAG_P) {
        requestDurationOnProcessing = true;
        cycleLatched                = true;
        processingRequested         = true;

        emit requestPlatformCurrent();
    }
    else if (currentFlag == CURRENT_FLAG_N) {
        algoPeriod++;
    }

    return publishCurrentInfo(currentFlag);
}

void Algo::processingSystem()
{
    if (!processingRequested || !voltageReady) return;

    processingRequested = false;
    voltageReady        = false;

    if (requestDurationOnProcessing)
        emit algoExecutionStarted(timingAlgo);   // -> TimeTable -> onAlgoDurationReady()
}

void Algo::postProcessingSystem()
{
    cycleCounter++;

    algoChargeMah += (algoDurationS * currentInfo.currentPlatform) / MAH_TO_AS_F;
    // Same charge, spread over the 10 ms step; the battery sees it in the next step
    platformAvgA = (algoDurationS >= SAMPLE_PERIOD_S_F)
                 ? static_cast<float>(currentInfo.currentPlatform)
                 : static_cast<float>(currentInfo.currentPlatform) * algoDurationS / SAMPLE_PERIOD_S_F;
    // Plot: the platform's own current for every step of the execution cycle,
    // so the plot shows how many steps the algo runs, not a scaled amplitude
    platformA = (algoDurationS > 0.0f) ? static_cast<float>(currentInfo.currentPlatform) : 0.0f;

    if (resetPeriodOnNextCycle) {
        resetPeriodOnNextCycle = false;
        if (currentFlag == CURRENT_FLAG_P)
            algoPeriod = 1;
    }

    // End of the execution cycle: release the latch
    if (cycleCounter >= cyclesPerExecution) {
        resetPeriodOnNextCycle = true;
        cycleLatched           = false;
        currentFlag            = CURRENT_FLAG_N;

        cycleCounter       = 0;
        cyclesPerExecution = 0;
        algoDurationS      = 0.0f;
    }

    dynamicsIndex++;
}

/*******************************************************************************
 * User part
 ******************************************************************************/
void Algo::processingUser(double vBat, float iBat)
{
    int   perf        = 0;
    float Ts          = algoPeriod * SAMPLE_PERIOD_S_F;
    float capacityMah = BATTERY_CAPACITY_MAH;

    if (isAdaptiveAlgo(estimatorAlgo)) {
        // One CC execution; Kalman K0/K2 runs only when CC asks for it.
        AdaptiveStepResult r = KALMAN_ADAPTIVE_Step(&adaptive, iBat, vBat);
        switch (r.regime) {
        case ADAPTIVE_REGIME_LP_K0: adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE_CC_K0; break;
        case ADAPTIVE_REGIME_LP_K2: adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE_CC_K2; break;
        default:                    adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE_CC;    break;
        }
        timingAlgo = adaptiveStepAlgo;   // duration = what actually ran
        socOutput  = r.soc;
        return;
    }

    // K0/K2: average measured current since the previous run (see KALMAN_USE_AVERAGE_CURRENT)
    float iKalman = iBat;
    if (KALMAN_USE_AVERAGE_CURRENT && iMeasCount > 0)
        iKalman = static_cast<float>(iMeasSum / iMeasCount);
    iMeasSum   = 0.0;
    iMeasCount = 0;

    switch (algoEstimatorOf(estimatorAlgo)) {
    case ALGO_TYPE_K0:
        KALMAN0_Predict(&k0, iKalman, Ts, capacityMah, &perf);
        socOutput = KALMAN0_Update(&k0, iBat, vBat);
        break;

    case ALGO_TYPE_K2:
        KALMAN_Predict(&k2, iKalman, Ts, capacityMah, &perf);
        socOutput = KALMAN_Update(&k2, iBat, vBat);
        break;

    case ALGO_TYPE_CC:
        socOutput = COULOMB_COUNTER_Step(&cc, iBat, Ts, capacityMah);
        break;

    default:
        break;
    }
}

/*******************************************************************************
 * Slots
 ******************************************************************************/
void Algo::onPlatformCurrentReady(double currentA)
{
    currentInfo.currentPlatform = currentA;
}

void Algo::onVoltageEstimatorDone(double vBat, float iSys, float iPlatform, float iBat, float soc)
{
    Q_UNUSED(iSys) Q_UNUSED(iPlatform) Q_UNUSED(soc)

    voltageReady = true;
    // The algorithm sees measured values, not the battery model's true ones
    const float  iMeas = iBat * (1.0f + SENSOR_CURRENT_GAIN_ERR) + SENSOR_CURRENT_OFFSET_A
                       + measNoise.currentNoise;
    const double vMeas = vBat + measNoise.voltageNoise;
    iMeasSum += iMeas;
    iMeasCount++;
    processing(vMeas, iMeas);
}

void Algo::onAlgoDurationReady(int durationUs)
{
    float durationS = static_cast<float>(durationUs) / 1000000.0f;

    algoDurationS      = durationS;
    cyclesPerExecution = (durationS <= SAMPLE_PERIOD_S_F) ? 1 : static_cast<int>(durationS / SAMPLE_PERIOD_S_F);
}
