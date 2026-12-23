#include "core/battery/BatteryModel.h"
#include "core/input/SimulatorInputProcessing.h"
#include <QDebug>

void BatteryModel::init(const SimulatorInput &input)
{
    paramsTable   = input.getBatteryParams();
    ocvPolynomial = input.getOcvPolynomial();
}

void BatteryModel::reset(double initialSoc)
{
    socReference.set(initialSoc);
    currentParams = {};
}

batteryParameters_t BatteryModel::stepAndGetParams(float currentA, float Ts)
{
    socReference.integrate(currentA, Ts);

    float soc    = getSoc();
    float dodPct = (1.0f - soc) * 100.0f;

    currentParams = findParamsByDod(dodPct);
    return currentParams;
}

batteryParameters_t BatteryModel::findParamsByDod(float dodPct) const
{
    if (paramsTable.isEmpty()) {
        qDebug() << "Lookup params is empty";
        return batteryParameters_t{};
    }

    // parameters.csv column "DoD [%]" actually holds SoC [%] in DESCENDING order
    // (94.58, 89.17, ..., 0.01). The old ascending-DoD search never matched, so
    // the last row (empty battery, R slow = 2.07 Ohm) was used for every SoC.
    // Region i is the first row whose SoC breakpoint is <= the current SoC.
    const float socPct = 100.0f - dodPct;
    for (const batteryParameters_t &row : paramsTable) {
        if (row.dod <= socPct)
            return row;
    }
    return paramsTable.last();
}

// Horner evaluation of the OCV polynomial at the current SoC
double BatteryModel::getOcv() const
{
    double soc = socReference.get();

    double ocv = ocvPolynomial[0];
    for (int i = 1; i < ocvPolynomial.size(); i++)
        ocv = ocv * soc + ocvPolynomial[i];
    return ocv;
}
