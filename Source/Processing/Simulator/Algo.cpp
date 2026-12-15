#include "Algo.h"

Algo::Algo(const algoConfig_t &config, QObject *parent)
    : QObject(parent)
    , config(config)
{
}

Algo::~Algo()
{
    if (estimator && estimatorState)
        estimator->destroy(estimatorState);
}

// Creates the state of the selected algorithm; reset() sets its initial SoC
void Algo::setEstimatorAlgo(algoId_t id)
{
    if (estimator && estimatorState)
        estimator->destroy(estimatorState);

    estimator      = AlgoRegistry::get(id);
    estimatorState = nullptr;
    lastLevelName  = AlgoRegistry::name(id);
    if (!estimator) return;

    // Parameters from the shared parameter base
    openept_algo_params_t params{};
    params.capacity_mAh = BATTERY_CAPACITY_MAH;
    estimatorState = estimator->create(&params, socOutput);
}

void Algo::setDynamics(const QVector<algoDynamicsEntry_t> &dynamics)
{
    this->dynamics = dynamics;
    dynamicsIndex  = 0;
}

// Puts Algo back to the state of a fresh object; the estimator restarts from
// initialSoc. Stop -> Play reuses the same SimulatorContainer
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

    // Estimator (whatever it is) restarts from the initial SoC
    if (estimator && estimatorState)
        estimator->reset(estimatorState, initialSoc);
    stepLevel      = -1;
    lastExecTimeUs = 0;
    lastLevelName  = estimator ? QString::fromUtf8(estimator->name) : QString();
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

    // The algorithm reports its own execution time, so the duration is known
    // only after the user part.
    stepLevel = -1;
    if (runUser)
        processingUser(vBat, iBat);
    processingSystem();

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
        emit algoExecutionStarted(lastLevelName, lastExecTimeUs);   // -> TimeTable -> onAlgoDurationReady()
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
    // Average measured current since the previous run (see KALMAN_USE_AVERAGE_CURRENT)
    float iAvg = iBat;
    if (KALMAN_USE_AVERAGE_CURRENT && iMeasCount > 0)
        iAvg = static_cast<float>(iMeasSum / iMeasCount);
    iMeasSum   = 0.0;
    iMeasCount = 0;

    if (!estimator || !estimatorState) return;

    openept_algo_input_t in{};
    in.current_A     = iBat;
    in.current_avg_A = iAvg;
    in.voltage_V     = vBat;
    in.dt_s          = algoPeriod * SAMPLE_PERIOD_S_F;   // [s] since the previous execution

    openept_algo_output_t out{};
    estimator->step(estimatorState, &in, &out);

    socOutput      = out.soc;
    stepLevel      = out.level;
    lastExecTimeUs = static_cast<int>(out.exec_time_us);
    const char *levelName = estimator->level_name ? estimator->level_name(out.level) : nullptr;
    lastLevelName  = levelName ? QString::fromUtf8(levelName) : QString::fromUtf8(estimator->name);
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
