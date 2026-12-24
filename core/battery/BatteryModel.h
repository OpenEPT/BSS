#ifndef BATTERYMODEL_H
#define BATTERYMODEL_H

#include <QVector>
#include "core/SimulatorTypes.h"
#include "core/battery/SocReference.h"

class SimulatorInput;

/*******************************************************************************
 * BatteryModel - battery SoC (coulomb counting), RC parameters by DoD and OCV.
 ******************************************************************************/
class BatteryModel
{
public:
    void init(const SimulatorInput &input);
    void reset(double initialSoc);
    void setCapacityMah(double mAh) { socReference.setCapacityMah(mAh); }

    // Integrates the battery current and returns the RC parameters for the new SoC
    batteryParameters_t stepAndGetParams(float currentA, float Ts);

    double getOcv() const;
    float  getSoc() const { return static_cast<float>(socReference.get()); }

    const batteryParameters_t          &getCurrentParams() const { return currentParams; }
    const QVector<batteryParameters_t> &getParamsTable()   const { return paramsTable;   }
    const QVector<double>              &getOcvPolynomial() const { return ocvPolynomial; }

private:
    batteryParameters_t findParamsByDod(float dodPct) const;

    SocReference                 socReference;
    QVector<batteryParameters_t> paramsTable;
    QVector<double>              ocvPolynomial;
    batteryParameters_t          currentParams = {};
};

#endif // BATTERYMODEL_H
