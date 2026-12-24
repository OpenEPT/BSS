#include "core/measured/MeasuredAlgoRunner.h"

#include <algorithm>

MeasuredAlgoRunner::MeasuredAlgoRunner(QObject *parent)
    : QObject(parent)
{
}

MeasuredAlgoRunner::~MeasuredAlgoRunner()
{
    destroyAll();
}

void MeasuredAlgoRunner::destroyAll()
{
    for (instance_t &a : instances)
        if (a.desc && a.state && a.desc->destroy) a.desc->destroy(a.state);
    instances.clear();
}

QStringList MeasuredAlgoRunner::algoNames() const
{
    QStringList names;
    for (algoId_t id : config.algos) names << AlgoRegistry::name(id);
    return names;
}

/*******************************************************************************
 * configure
 ******************************************************************************/
bool MeasuredAlgoRunner::configure(const config_t &cfg, QString *error)
{
    auto fail = [error](const QString &msg) { if (error) *error = msg; return false; };

    if (cfg.algos.isEmpty())  return fail("No algorithm selected");
    if (cfg.binMs <= 0.0)     return fail("Bin length must be > 0 ms");

    // Battery parameters for the algorithms, same files as the simulator
    // (BSS-DataStorage inputs/battery). Missing files keep the built-in values.
    const bool haveParams = !cfg.parametersCsv.isEmpty();
    const bool havePoly   = !cfg.ocvPolyCsv.isEmpty();
    if (haveParams && !battery.loadParametersCSV(cfg.parametersCsv))
        return fail(QString("Cannot read %1").arg(cfg.parametersCsv));
    if (havePoly && !battery.loadOcvPolynomialCSV(cfg.ocvPolyCsv))
        return fail(QString("Cannot read %1").arg(cfg.ocvPolyCsv));

    destroyAll();
    config = cfg;

    const QVector<double>      &poly = battery.getOcvPolynomial();
    const algoBatteryColumns_t &rc   = battery.getAlgoBatteryColumns();
    openept_algo_params_t params{};
    params.capacity_mAh = cfg.capacityMah;
    if (havePoly) {
        params.ocv_poly   = poly.constData();
        params.ocv_poly_n = static_cast<uint32_t>(poly.size());
    }
    if (haveParams) {
        params.regions        = static_cast<uint32_t>(rc.socPct.size());
        params.region_soc_pct = rc.socPct.constData();
        params.r_slow         = rc.rSlow.constData();
        params.c_slow         = rc.cSlow.constData();
        params.r_fast         = rc.rFast.constData();
        params.c_fast         = rc.cFast.constData();
        params.r_series       = rc.rAverage.constData();
    }

    for (int k = 0; k < cfg.algos.size(); k++) {
        const algoId_t id = cfg.algos[k];
        instance_t a;
        a.periodBins = (k < cfg.periodBins.size() && cfg.periodBins[k] > 0) ? cfg.periodBins[k] : 1;
        a.desc = AlgoRegistry::get(id);
        if (!a.desc || !a.desc->create) {
            destroyAll();
            return fail(QString("Unknown algorithm index %1").arg(id));
        }
        openept_algo_params_t p = params;
        if (k < cfg.capacitiesMah.size() && cfg.capacitiesMah[k] > 0.0) p.capacity_mAh = cfg.capacitiesMah[k];
        a.initialSoc = std::clamp(cfg.initialSoc + (k < cfg.initialSocOffsets.size() ? cfg.initialSocOffsets[k] : 0.0),
                                  0.0, 1.0);
        a.state = a.desc->create(&p, a.initialSoc);
        a.soc   = a.initialSoc;
        instances.append(a);
    }
    reset();
    return true;
}

void MeasuredAlgoRunner::reset()
{
    for (instance_t &a : instances) {
        if (a.desc && a.state && a.desc->reset) a.desc->reset(a.state, a.initialSoc);
        a.soc        = a.initialSoc;
        a.periodSumI = 0.0;
        a.periodCnt  = 0;
        a.executions = 0;
    }
    haveKey = restartPending = false;
    lastKeyMs = keyOffsetMs = binStartMs = 0.0;
    binSumV = binSumI = 0.0;
    binCount = 0;
    lastBinV = lastBinI = 0.0;
}

/*******************************************************************************
 * Samples in
 ******************************************************************************/
void MeasuredAlgoRunner::onVoltageCurrentSamples(QVector<double> voltage, QVector<double> current,
                                                 QVector<double> voltageKeys, QVector<double> currentKeys)
{
    Q_UNUSED(currentKeys)   // current is sampled with the voltage; the voltage key is the time
    if (instances.isEmpty()) return;

    const int n = std::min({voltage.size(), current.size(), voltageKeys.size()});
    if (n == 0) return;

    // Acquisition restarted (keys from zero again) or a new record: continue the
    // time base from the last accepted sample
    if (haveKey && (restartPending || voltageKeys[n - 1] <= lastKeyMs)) {
        keyOffsetMs += lastKeyMs - voltageKeys[0] + config.binMs;
        lastKeyMs    = voltageKeys[0] - config.binMs;
        restartPending = false;
    }

    outT.clear(); outV.clear(); outI.clear();
    outSoc  = QVector<QVector<double>>(instances.size());
    outLevel = QVector<QVector<int>>(instances.size());

    for (int k = 0; k < n; k++) {
        const double rawKey = voltageKeys[k];
        if (haveKey && rawKey <= lastKeyMs) continue;   // already seen
        const double t = rawKey + keyOffsetMs;

        if (!haveKey) {
            haveKey    = true;
            binStartMs = t;
        }
        lastKeyMs = rawKey;

        // Close every bin that ends at or before this sample
        while (t >= binStartMs + config.binMs) {
            closeBin(binStartMs + config.binMs);
            binStartMs += config.binMs;
        }
        binSumV += voltage[k];
        binSumI += current[k] / 1000.0;   // mA -> A
        binCount++;
    }

    if (!outT.isEmpty())
        emit sigBins(outT, outV, outI, outSoc, outLevel);
}

void MeasuredAlgoRunner::flush()
{
    if (instances.isEmpty() || binCount == 0) return;
    outT.clear(); outV.clear(); outI.clear();
    outSoc   = QVector<QVector<double>>(instances.size());
    outLevel = QVector<QVector<int>>(instances.size());
    closeBin(binStartMs + config.binMs);
    binStartMs += config.binMs;
    emit sigBins(outT, outV, outI, outSoc, outLevel);
}

/*******************************************************************************
 * One bin
 ******************************************************************************/
void MeasuredAlgoRunner::closeBin(double binEndMs)
{
    // An empty bin (sampling slower than binMs, or a gap) holds the last value
    if (binCount > 0) {
        lastBinV = binSumV / binCount;
        lastBinI = binSumI / binCount;
    }
    const double v = lastBinV;
    const double i = lastBinI;
    binSumV = binSumI = 0.0;
    binCount = 0;

    outT.append(binEndMs / 1000.0);
    outV.append(v);
    outI.append(i);

    for (int a = 0; a < instances.size(); a++) {
        instance_t &inst = instances[a];
        inst.periodSumI += i;
        inst.periodCnt++;

        int level = -1;
        if (inst.periodCnt >= inst.periodBins) {
            openept_algo_input_t in{};
            in.current_A     = i;
            in.current_avg_A = inst.periodSumI / inst.periodCnt;
            in.voltage_V     = v;
            in.dt_s          = inst.periodCnt * config.binMs / 1000.0;

            openept_algo_output_t out{};
            if (inst.state && inst.desc->step) {
                inst.desc->step(inst.state, &in, &out);
                inst.soc = out.soc;
                level    = out.level;
            }
            inst.executions++;
            inst.periodSumI = 0.0;
            inst.periodCnt  = 0;
        }
        outSoc[a].append(inst.soc * 100.0);
        outLevel[a].append(level);
    }
}
