#include "core/input/NoiseGenerator.h"
#include "core/input/SimulatorInputProcessing.h"

noiseSample_t NoiseGenerator::getNoise(int sampleIndex) const
{
    return input.getNoise(sampleIndex);
}
