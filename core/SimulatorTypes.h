/**
 * @file    SimulatorTypes.h
 * @brief   Shared constants, enums and data structures of the simulator.
 *
 * Single source of truth for every type that crosses a module boundary.
 * Naming convention used across the simulator:
 *   - types:       lowerCamelCase with suffix  _t (struct) / _e (enum)
 *   - enumerators: UPPER_SNAKE_CASE with the enum's prefix (PLATFORM_..., CURRENT_FLAG_...)
 *   - constants:   UPPER_SNAKE_CASE, unit as suffix (_S, _MAH, ...)
 *
 * Comments marked "BUG-n" point to behaviour that was preserved 1:1 during the
 * refactor but is most likely unintended. See REFACTOR_NOTES.md.
 */

#ifndef SIMULATORTYPES_H
#define SIMULATORTYPES_H

#include <QMetaType>
#include <QVector>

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
// true: the SoC algorithms get the battery parameters (capacity, OCV polynomial,
// R/C regions) from the loaded input files (BSS-DataStorage); false: they use
// the values built into the Algo library.
constexpr bool   ALGO_PARAMS_FROM_INPUT_FILES = true;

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
 * Algorithm
 *
 * The simulator does not know which algorithms exist: they come from the
 * prebuilt Algo library and from UserAlgos/ through AlgoRegistry, and are
 * referred to by their index in AlgoRegistry (algoId).
 ******************************************************************************/
typedef int algoId_t;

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

/* parameters.csv columns in double precision, handed to the SoC algorithm
 * (openept_algo_params_t); the battery model keeps using batteryParameters_t. */
typedef struct algoBatteryColumns_t {
    QVector<double> socPct;     // "DoD [%]" column: upper SoC of the region [%]
    QVector<double> rSlow;
    QVector<double> cSlow;
    QVector<double> rFast;
    QVector<double> cFast;
    QVector<double> rAverage;   // series resistance used by the algorithms
} algoBatteryColumns_t;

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
    int           algoIndex;   // column "Exe" (kept in the file format; the execution
                               // time now comes from the algorithm itself)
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
    // Execution level reported by the algorithm if it ran in this step, else -1
    // (0 = light; higher = heavier, e.g. markers in the plots)
    int               algoLevel  = -1;
    electricCharges_t charge;
} simulationStepValues_t;

#endif // SIMULATORTYPES_H
