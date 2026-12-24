#ifndef SOCREFERENCE_H
#define SOCREFERENCE_H

#include "core/SimulatorTypes.h"

/*******************************************************************************
 * SocReference - reference SoC by coulomb counting, clamped to [0, 1].
 ******************************************************************************/
class SocReference
{
public:
    void   set(double soc) { this->soc = soc; }
    double get() const     { return soc; }
    void   setCapacityMah(double mAh) { capacityAs = static_cast<float>(mAh) * MAH_TO_AS_F; }   // float product as the default

    // Integrates current [A] over Ts [s] and returns the new SoC [0..1]
    double integrate(double currentA, double Ts);

private:
    double soc        = 1.0;
    double capacityAs = BATTERY_CAPACITY_MAH * MAH_TO_AS_F;   // float product, kept 1:1
};

#endif // SOCREFERENCE_H
