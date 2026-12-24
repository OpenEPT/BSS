#include "core/SimulatorContainer.h"
#include <algorithm>

#include <QFileInfo>
#include <QDebug>

SimulatorContainer::SimulatorContainer(algoId_t       algoId,
                                       platformType_e platform,
                                       QObject       *parent)
    : QObject(parent)
{
    algoConfig_t config;
    config.periodMode = ALGO_PERIOD_FROM_FILE;

    platformCurrent         = new PlatformCurrent(platform, this);
    selectedAlgo            = algoId;
    timeTable               = new TimeTable(AlgoRegistry::name(algoId), this);
    algo                    = new Algo(config, this);
    batteryCurrentGenerator = new BatteryCurrentGenerator(this);
    voltageEstimator        = new VoltageEstimator(this);

    batteryCurrentGenerator->setAlgo(algo);

    // Algo <-> PlatformCurrent
    connect(algo, &Algo::requestPlatformCurrent,
            platformCurrent, &PlatformCurrent::onPlatformCurrentRequested, Qt::DirectConnection);
    connect(platformCurrent, &PlatformCurrent::platformCurrentReady,
            algo, &Algo::onPlatformCurrentReady, Qt::DirectConnection);

    // Algo <-> TimeTable
    connect(algo, &Algo::algoExecutionStarted,
            timeTable, &TimeTable::onAlgoExecutionStarted, Qt::DirectConnection);
    connect(timeTable, &TimeTable::algoDurationReady,
            algo, &Algo::onAlgoDurationReady, Qt::DirectConnection);

    // BatteryCurrentGenerator -> VoltageEstimator
    connect(batteryCurrentGenerator, &BatteryCurrentGenerator::batteryCurrentReady,
            voltageEstimator, &VoltageEstimator::calculateTerminalVoltage, Qt::DirectConnection);

    // VoltageEstimator -> online sample (must stay connected before Algo)
    connect(voltageEstimator, &VoltageEstimator::terminalVoltageCalculated, this,
            [this](double vBat, float iSys, float iPlatform, double iBat, float soc) {
                if (offlineMode) return;
                // BUG-8: socSystem is the value of the previous step
                emit dataSample(timeS, vBat, iSys, iPlatform, iBat,
                                soc * 100.0f, stepValues.socSystem);
            }, Qt::DirectConnection);

    // VoltageEstimator -> Algo processing
    connect(voltageEstimator, &VoltageEstimator::terminalVoltageCalculated,
            algo, &Algo::onVoltageEstimatorDone, Qt::DirectConnection);
}

/*******************************************************************************
 * Output file
 ******************************************************************************/
bool SimulatorContainer::openOutputFile()
{
    outputStream.reset();
    outputFile = std::make_unique<QFile>(outputFilePath);

    if (!outputFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Cannot open output file:" << outputFile->errorString();
        return false;
    }

    outputStream = std::make_unique<QTextStream>(outputFile.get());
    // BUG-3: AlgoDuration is in [us], not [ms]
    *outputStream << "K,Flag[N,P,S],Ibat[A],Vbat[V],IPlat[A],SoCIsys[%],"
                     "SoCIbat[%],WhichAlgo[Type],AlgoDuration[ms],"
                     "ElectricChargeBattery[mAh],ElectricChargeSystem[mAh],"
                     "ElectricChargeAlgo[mAh],SoCAlgo[%]\n";
    return true;
}

void SimulatorContainer::writeOutputRow(currentFlag_e flag, float iBat, double vBat, float iPlatform,
                                        float socSystemPct, float socBatteryPct,
                                        double chargeBattery, double chargeSystem, double chargeAlgo)
{
    if (!outputStream) return;

    *outputStream << sampleIndex                      << ","
                  << currentFlagName(flag)            << ","
                  << iBat                             << ","
                  << vBat                             << ","
                  << iPlatform                        << ","
                  << socSystemPct                     << ","
                  << socBatteryPct                    << ","
                  << timeTable->getLastName()         << ","
                  << timeTable->getLastDurationUs()   << ","
                  << chargeBattery                    << ","
                  << chargeSystem                     << ","
                  << chargeAlgo                       << ","
                  << this->algo->getSocOutput() * 100.0 << "\n";
    outputStream->flush();
}

/*******************************************************************************
 * loadFiles
 ******************************************************************************/
bool SimulatorContainer::loadFiles()
{
    const bool fixedPeriod = (periodMode == ALGO_PERIOD_FIXED);
    const QString *requiredPaths[] = { &paramsFilePath, &ocvPolyFilePath, &ocvSocFilePath,
                                       &currentFilePath, &noiseFilePath, &flagsFilePath };
    for (const QString *path : requiredPaths) {
        if (fixedPeriod && path == &flagsFilePath) continue;   // no flags in Fixed mode
        if (path->isEmpty()) {
            emit loadError("Not all file paths are set");
            return false;
        }
    }

    // The output CSV is opened by startOutput() when a simulation starts,
    // so every run gets its own file.

    struct loadStep_t {
        bool (SimulatorInput::*load)(const QString &);
        const QString &path;
        const char    *error;
        const char    *name;    // shown while loading
    };
    const loadStep_t loadSteps[] = {
        { &SimulatorInput::loadParametersCSV,    paramsFilePath,  "Failed to load parameters",    "Parameters" },
        { &SimulatorInput::loadOcvPolynomialCSV, ocvPolyFilePath, "Failed to load OCV poly",      "OCV poly"   },
        { &SimulatorInput::loadOcvSocCurveCSV,   ocvSocFilePath,  "Failed to load OCV SoC curve", "OCV curve"  },
        { &SimulatorInput::loadCurrentCSV,       currentFilePath, "Failed to load current CSV",   "Current"    },
        { &SimulatorInput::loadNoiseCSV,         noiseFilePath,   "Failed to load noise CSV",     "Noise"      },
        { &SimulatorInput::loadAlgoDynamicsCSV,  flagsFilePath,   "Failed to load flag CSV",      "Flags"      },
    };
    // Fixed mode does not read the flags file (last step)
    const int stepCount = int(sizeof(loadSteps) / sizeof(loadSteps[0])) - (fixedPeriod ? 1 : 0);
    int       stepIndex = 0;
    for (const loadStep_t &step : loadSteps) {
        if (stepIndex >= stepCount) break;
        emit loadProgress(stepIndex++, stepCount,
                          QString("%1: %2").arg(step.name, QFileInfo(step.path).fileName()));
        if (!(input.*step.load)(step.path)) {
            emit loadError(step.error);
            return false;
        }
    }

    algo->setPeriodMode(periodMode, fixedPeriodSamples);
    algo->setDynamics(fixedPeriod ? QVector<algoDynamicsEntry_t>{} : input.getAlgoDynamics());
    // Battery parameters for the algorithm: capacity + the loaded OCV polynomial
    // and R/C regions (the arrays only need to live during create)
    const QVector<double>       &poly = input.getOcvPolynomial();
    const algoBatteryColumns_t  &rc   = input.getAlgoBatteryColumns();
    openept_algo_params_t algoParams{};
    algoParams.capacity_mAh = algoCapacityMah > 0.0 ? algoCapacityMah : batteryCapacityMah;
    if (ALGO_PARAMS_FROM_INPUT_FILES) {
        algoParams.ocv_poly       = poly.constData();
        algoParams.ocv_poly_n     = static_cast<uint32_t>(poly.size());
        algoParams.regions        = static_cast<uint32_t>(rc.socPct.size());
        algoParams.region_soc_pct = rc.socPct.constData();
        algoParams.r_slow         = rc.rSlow.constData();
        algoParams.c_slow         = rc.cSlow.constData();
        algoParams.r_fast         = rc.rFast.constData();
        algoParams.c_fast         = rc.cFast.constData();
        algoParams.r_series       = rc.rAverage.constData();
    }
    algo->setEstimatorAlgo(selectedAlgo, algoParams);
    batteryModel.init(input);
    voltageEstimator->init(&batteryModel);

    sampleIndex = 0;
    charges     = {};

    emit loadSuccess();
    return true;
}

/*******************************************************************************
 * step
 ******************************************************************************/
void SimulatorContainer::step()
{
    if (isFinished()) return;

    const QVector<float> &currentMa = input.getCurrent();
    const QVector<float> &timeMs    = input.getTime();

    // True system current [A]. The noise is NOT added here any more: it is a
    // measurement error and only the algorithms see it (Algo::onVoltageEstimatorDone).
    double iSys = 0.0;
    if (sampleIndex < currentMa.size())
        iSys = currentMa[sampleIndex] / 1000.0;
    algo->setMeasurementNoise(noiseGenerator.getNoise(sampleIndex));

    if (sampleIndex < timeMs.size())
        timeS = timeMs[sampleIndex] / 1000.0f;

    double socSystemPct = systemSocReference.integrate(iSys, SAMPLE_PERIOD_S) * 100.0;

    // Runs Algo pre-processing, VoltageEstimator and Algo processing
    batteryCurrentGenerator->step(iSys);

    const batteryCurrents_t &currents = batteryCurrentGenerator->getCurrents();
    double vBat          = voltageEstimator->getVoltages().vTerminal;
    double socBatteryPct = batteryModel.getSoc() * 100.0;

    // Cumulative electric charges [mAh]
    double dt = 0.0;
    if (sampleIndex > 0 && sampleIndex < timeMs.size())
        dt = (timeMs[sampleIndex] - timeMs[sampleIndex - 1]) / 1000.0;

    charges.battery += (currents.iBat * dt) / MAH_TO_AS;
    charges.system  += (iSys          * dt) / MAH_TO_AS;
    charges.algo     = algo->getAlgoChargeMah();

    // BUG-3: the "battery charge" column gets the algo charge
    writeOutputRow(batteryCurrentGenerator->getOutputFlag(),
                   currents.iBat, vBat, currents.iPlatform,
                   socSystemPct, socBatteryPct,
                   algo->getAlgoChargeMah(), charges.system, charges.algo);

    stepValues.iBat       = currents.iBat;
    stepValues.vBat       = vBat;
    stepValues.iSys       = iSys;
    stepValues.iPlatform  = currents.iPlatform;
    stepValues.socBattery = socBatteryPct;
    stepValues.socSystem  = socSystemPct;
    stepValues.charge     = charges;
    stepValues.algoSoc    = algo->getSocOutput();
    stepValues.algoLevel  = algo->getStepLevel();

    sampleIndex++;
}

/*******************************************************************************
 * reset / isFinished
 ******************************************************************************/
void SimulatorContainer::reset(double initialSoc)
{
    sampleIndex = 0;
    charges     = {};
    voltageEstimator->init(&batteryModel);
    systemSocReference.set(initialSoc);
    batteryModel.reset(initialSoc);
    algo->reset(static_cast<float>(std::clamp(initialSoc + algoSocOffset, 0.0, 1.0)));
    timeTable->reset(AlgoRegistry::name(selectedAlgo));
}

bool SimulatorContainer::isFinished() const
{
    return sampleIndex >= getNumberOfSamples();
}
