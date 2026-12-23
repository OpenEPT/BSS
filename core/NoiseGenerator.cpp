#include "NoiseGenerator.h"
#include "SimulatorInputProcessing.h"

noiseSample_t NoiseGenerator::getNoise(int sampleIndex) const
{
    return input.getNoise(sampleIndex);
}
