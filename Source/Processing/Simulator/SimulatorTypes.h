/**
 * @file    SimulatorTypes.h
 * @brief   Shared constants, enums and data structures of the simulator.
 *
 * Single source of truth for every type that crosses a module boundary.
 * Naming convention used across the simulator:
 *   - types:       lowerCamelCase with suffix  _t (struct) / _e (enum)
 *   - enumerators: UPPER_SNAKE_CASE with the enum's prefix (ALGO_TYPE_..., PLATFORM_...)
 *   - constants:   UPPER_SNAKE_CASE, unit as suffix (_S, _MAH, ...)
 *
 * Comments marked "BUG-n" point to behaviour that was preserved 1:1 during the
 * refactor but is most likely unintended. See REFACTOR_NOTES.md.
 */

#ifndef SIMULATORTYPES_H
#define SIMULATORTYPES_H

#include <QMetaType>

/*******************************************************************************
 * Constants
 ******************************************************************************/

// Sampling period. Both precisions are kept on purpose: the original code mixes
// float and double arithmetic and the results must stay bit-identical.
constexpr double SAMPLE_PERIOD_S   = 0.01;
constexpr float  SAMPLE_PERIOD_S_F = 0.01f;

constexpr float  BATTERY_CAPACITY_MAH = 457.0f;

// Measurement model: the battery model always gets the TRUE current, the algorithms
// get what a real sensor would report:
//   I_meas = I_true * (1 + gain) + offset + noise.csv current column
//   V_meas = V_true + noise.csv voltage column
// With offset = gain = 0 only the white noise is left, and coulomb counting is
// almost perfect again. A few mA of offset is typical for a cheap shunt amplifier.
constexpr float  SENSOR_CURRENT_OFFSET_A = 0.003f;   // +3 mA
constexpr float  SENSOR_CURRENT_GAIN_ERR = 0.01f;    // +1 %

// K0/K2 predict with the AVERAGE measured current since their previous run
// (sum of every sample / number of samples), as firmware with a running charge
// accumulator would. false = the single current sample at the moment of the run
// times the whole period, which misses everything in between.
// CC (coulomb counting) always uses the single sample, so its period still matters.
constexpr bool   KALMAN_USE_AVERAGE_CURRENT = true;

// false: ONE reference battery for all algorithms. It is driven by the system
// current only, so every tab has the identical, exact terminal voltage and SoC,
// and all methods are compared against the same truth. The algorithm's own
// consumption is only reported (ElectricChargeAlgo, IPlat column).
// true: the averaged platform current is also drawn from the battery (each tab
// then has its own battery, differences ~1 mV).
constexpr bool   PLATFORM_CURRENT_IN_BATTERY = false;

// 1 mAh = 3.6 As (same float/double split as above)
constexpr double MAH_TO_AS   = 3.6;
constexpr float  MAH_TO_AS_F = 3.6f;

/*******************************************************************************
 * Current flag (column "Flag" of the flags CSV, column "Flag" of the output CSV)
 ******************************************************************************/
typedef enum currentFlag_e {
    CURRENT_FLAG_N = 0,   // No algo execution, platform off:  iBat = iSys
    CURRENT_FLAG_P = 1,   // Parallel, algo runs, platform on: iBat = iSys + iPlatform
    CURRENT_FLAG_S = 2,   // S regime, platform off:           iBat = iSys
} currentFlag_e;

inline const char *currentFlagName(currentFlag_e flag)
{
    switch (flag) {
    case CURRENT_FLAG_N: return "N";
    case CURRENT_FLAG_P: return "P";
    case CURRENT_FLAG_S: return "S";
    }
    return "UNKNOWN";
}

/*******************************************************************************
 * Algorithm type
 ******************************************************************************/
typedef enum algoType_e {
    ALGO_TYPE_CC = 0,
    ALGO_TYPE_K0,
    ALGO_TYPE_K2,
    ALGO_TYPE_ADAPTIVE_CC,
    ALGO_TYPE_ADAPTIVE_CC_K0,
    ALGO_TYPE_ADAPTIVE_CC_K2,
    ALGO_TYPE_ADAPTIVE,         // the adaptive method as selected in the GUI;
                                // each execution is one of the ADAPTIVE_CC* above
} algoType_e;
Q_DECLARE_METATYPE(algoType_e)

inline bool isAdaptiveAlgo(algoType_e algo)
{
    return algo == ALGO_TYPE_ADAPTIVE    || algo == ALGO_TYPE_ADAPTIVE_CC
        || algo == ALGO_TYPE_ADAPTIVE_CC_K0 || algo == ALGO_TYPE_ADAPTIVE_CC_K2;
}

/* Base estimator of an algo type. Used only for the non-adaptive paths;
 * adaptive types are handled explicitly (Algo::processingUser, TimeTable, names). */
inline algoType_e algoEstimatorOf(algoType_e algo)
{
    switch (algo) {
    case ALGO_TYPE_ADAPTIVE_CC:    return ALGO_TYPE_CC;
    case ALGO_TYPE_ADAPTIVE_CC_K0: return ALGO_TYPE_K0;
    case ALGO_TYPE_ADAPTIVE_CC_K2: return ALGO_TYPE_K2;
    default:                       return algo;
    }
}

/* Value of column "Exe" in the flags CSV -> algo type (unknown -> CC). */
inline algoType_e algoTypeFromFileIndex(int index)
{
    switch (index) {
    case 1:  return ALGO_TYPE_CC;
    case 2:  return ALGO_TYPE_K0;
    case 3:  return ALGO_TYPE_K2;
    case 4:  return ALGO_TYPE_ADAPTIVE_CC;
    case 5:  return ALGO_TYPE_ADAPTIVE_CC_K0;
    case 6:  return ALGO_TYPE_ADAPTIVE_CC_K2;
    default: return ALGO_TYPE_CC;
    }
}

/* Name written to the output CSV (WhichAlgo column). */
inline const char *algoTypeName(algoType_e algo)
{
    switch (algo) {
    case ALGO_TYPE_ADAPTIVE:       return "ADAPTIVE";
    case ALGO_TYPE_ADAPTIVE_CC:    return "A_CC";
    case ALGO_TYPE_ADAPTIVE_CC_K0: return "A_CC_K0";
    case ALGO_TYPE_ADAPTIVE_CC_K2: return "A_CC_K2";
    default: break;
    }
    switch (algoEstimatorOf(algo)) {
    case ALGO_TYPE_CC: return "CC";
    case ALGO_TYPE_K0: return "K0";
    case ALGO_TYPE_K2: return "K2";
    default:           return "UNKNOWN";
    }
}

typedef enum algoPeriodMode_e {
    ALGO_PERIOD_FROM_FILE = 0,  // Execution moments come from the flags CSV
    ALGO_PERIOD_FIXED     = 1,  // Execution every algoConfig_t::fixedPeriod samples
} algoPeriodMode_e;

typedef struct algoConfig_t {
    algoPeriodMode_e periodMode  = ALGO_PERIOD_FROM_FILE;
    int              fixedPeriod = 100;   // [samples], used only in ALGO_PERIOD_FIXED
} algoConfig_t;

/*******************************************************************************
 * Platform (hardware that runs the algorithm)
 ******************************************************************************/
typedef enum platformType_e {
    PLATFORM_ESP32 = 0,
    PLATFORM_NXP,
    PLATFORM_STM32,
    PLATFORM_NRF,
    PLATFORM_COUNT
} platformType_e;
Q_DECLARE_METATYPE(platformType_e)

inline int platformCurrentMa(platformType_e platform)
{
    switch (platform) {
    case PLATFORM_ESP32: return 10;
    case PLATFORM_NXP:   return 100;
    case PLATFORM_STM32: return 10;
    case PLATFORM_NRF:   return 60;
    default:             return 0;
    }
}

inline const char *platformName(platformType_e platform)
{
    switch (platform) {
    case PLATFORM_ESP32: return "ESP32";
    case PLATFORM_NXP:   return "NXP";
    case PLATFORM_STM32: return "STM32";
    case PLATFORM_NRF:   return "NRF";
    default:             return "UNKNOWN";
    }
}

/*******************************************************************************
 * Input data (CSV rows)
 ******************************************************************************/
typedef struct batteryParameters_t {
    int   region;
    float dod;          // [%]
    float rSlow;
    float cSlow;
    float rFast;
    float cFast;
    float rInternal;
    float rBorder;
    float rAverage;
} batteryParameters_t;

typedef struct ocvSocPoint_t {
    float soc;
    float ocv;
} ocvSocPoint_t;

typedef struct noiseSample_t {
    float currentNoise;
    float voltageNoise;
} noiseSample_t;

typedef struct algoDynamicsEntry_t {
    currentFlag_e flag;
    int           algoIndex;   // column "Exe", see algoTypeFromFileIndex()
} algoDynamicsEntry_t;

/*******************************************************************************
 * Runtime data
 ******************************************************************************/
typedef struct algoCurrentInfo_t {
    currentFlag_e flag            = CURRENT_FLAG_N;
    double        currentPlatform = 0.0;   // [A]
    float         time            = 0;     // [s]
} algoCurrentInfo_t;

typedef struct batteryCurrents_t {
    double iSys      = 0.0;   // [A]
    double iPlatform = 0.0;   // [A]
    double iBat      = 0.0;   // [A]
} batteryCurrents_t;

typedef struct terminalVoltages_t {
    double vSlow     = 0.0;   // [V]
    double vFast     = 0.0;   // [V]
    double vTerminal = 0.0;   // [V]
} terminalVoltages_t;

typedef struct electricCharges_t {
    double battery = 0.0;     // [mAh]
    double system  = 0.0;     // [mAh]
    double algo    = 0.0;     // [mAh]
} electricCharges_t;

/* Values of the last executed simulation step. */
typedef struct simulationStepValues_t {
    double            iBat       = 0.0;   // [A]
    double            vBat       = 0.0;   // [V]
    double            iSys       = 0.0;   // [A]
    double            iPlatform  = 0.0;   // [A]
    double            socBattery = 0.0;   // [%]
    double            socSystem  = 0.0;   // [%]
    double            algoSoc    = 0.0;   // [0..1] output of the user algorithm
    // Adaptive only: ADAPTIVE_CC / _CC_K0 / _CC_K2 if it ran in this step, else ADAPTIVE
    algoType_e        adaptiveStepAlgo = ALGO_TYPE_ADAPTIVE;
    electricCharges_t charge;
} simulationStepValues_t;

#endif // SIMULATORTYPES_H
