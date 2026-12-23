#ifndef NOISEGENERATOR_H
#define NOISEGENERATOR_H

#include "core/SimulatorTypes.h"

class SimulatorInput;

/*******************************************************************************
 * NoiseGenerator - per-sample measurement noise (currently read from file).
 ******************************************************************************/
class NoiseGenerator
{
public:
    explicit NoiseGenerator(const SimulatorInput &input) : input(input) {}

    noiseSample_t getNoise(int sampleIndex) const;

private:
    const SimulatorInput &input;
};

#endif // NOISEGENERATOR_H
