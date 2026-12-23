#include "core/battery/SocReference.h"
#include <algorithm>

double SocReference::integrate(double currentA, double Ts)
{
    soc -= (currentA * Ts) / capacityAs;
    soc  = std::clamp(soc, 0.0, 1.0);
    return soc;
}
