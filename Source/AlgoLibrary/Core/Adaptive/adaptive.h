/**
 * @file    adaptive.h
 * @brief   Header file for adaptive.c
 * @version 1.0.0
 * @date    05.03.2026
 * @author  Filip Radojevic & Haris Turkmanovic
 */

#ifndef KALMAN_ADAPTIVE_H
#define KALMAN_ADAPTIVE_H

#ifdef __cplusplus
extern "C" {
#endif


/*******************************************************************************
 * Includes
 ******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include "../Kalman/kalman.h"
#include "../Kalman/kalman0.h"
/* main_config.h exists only in Kalman-main (App/). Without it (e.g. in the Qt
 * simulator's AlgoLibrary) CHOOSE_PLATFORM defaults to 0: no file output,
 * KALMAN_ADAPTIVE_Init/Step work the same. */
#if defined(__has_include)
#  if __has_include("../App/main_config.h")
#    include "../App/main_config.h"
#  endif
#endif
#ifndef CHOOSE_PLATFORM
#  define CHOOSE_PLATFORM 0
#endif
#include "load_profiler.h"
#include "../../Parameters/parameters_management.h"
#include "../../Parameters/battery_parameters.h"
#include "../../Parameters/core_parameters.h"
#include "../../Parameters/other_parameters.h"
#include "../../ComplexOperations/Poly/poly.h"

/*******************************************************************************
 * Defines
 ******************************************************************************/

/* Offline run only (KALMAN_ADAPTIVE_Run). Battery / Core / Other parameters are in
 * AlgoLibrary/Parameters/ (battery_parameters.h, core_parameters.h, other_parameters.h). */
#define INPUT_FILE_PATH           "current_pattern.csv" /* Path to input CSV file with current data */
#define ADAPTIVE_MAX_SAMPLES      150000                /* Maximum number of samples to process (adjust as needed) */
#define SOC_START_KALMAN          100.0f                /* [%] */
#define SOC_START_SIGNAL          100.0f                /* [%] */

/*******************************************************************************
 * Typedefs
 ******************************************************************************/

typedef struct {
    double voltage;
    double current;
    double time;
} KalmanSample;


#if CHOOSE_PLATFORM == 1

typedef struct {
    FILE *lp;
    FILE *results;
} SimOutputFiles;

#endif

typedef struct {
    Kalman        *k2_h;
    Kalman0       *k0_h;

    KalmanSample  *data;
    int            num_samples;

#if CHOOSE_PLATFORM == 1
    
    SimOutputFiles files;

#endif
} AdaptiveKalman;

/*******************************************************************************
 * Step API (one call per LP execution, used by the simulator and by Run)
 ******************************************************************************/

/* What ran during one KALMAN_ADAPTIVE_Step() call */
typedef enum {
    ADAPTIVE_REGIME_LP    = 0,   /* LP only, no Kalman             */
    ADAPTIVE_REGIME_LP_K0 = 1,   /* LP + Kalman0 predict/update    */
    ADAPTIVE_REGIME_LP_K2 = 2,   /* LP + Kalman2 predict/update    */
} AdaptiveRegime;

/* Complete state of the adaptive estimator. No battery model, no files. */
typedef struct {
    Kalman        k2;
    Kalman0       k0;
    LoadProfiler  lp;

    int           selected_kalman;  /* 1 = K0, 2 = K2 */
    uint8_t       kalman_changed;   /* re-init the selected Kalman on its next run */
    float_point_t res_duration;     /* [s] time K2 residual has been below RES_EXIT_THRESHOLD */
    float_point_t soc;              /* [0..1] last estimate */
    float_point_t T2;               /* [s] LP period = Ts of the last Kalman run */
    float_point_t kep;              /* [s] LP delta t */
    int           perf_k0;
    int           perf_k2;
} AdaptiveEstimator;

typedef struct {
    AdaptiveRegime regime;    /* what ran in this step                         */
    float_point_t  soc;       /* [0..1] estimate after the step                */
    float_point_t  period;    /* [s] Ts used by the Kalman (LP period T2)      */
    float_point_t  residual;  /* [V] residual of the Kalman that ran (0 if LP) */
} AdaptiveStepResult;

/* soc_start in [0..1] */
void KALMAN_ADAPTIVE_Init(AdaptiveEstimator *est, float_point_t soc_start);

/* Call once every LP_PROFILER_PERIOD with the measured battery current [A]
 * (platform current included) and terminal voltage [V].
 * LP always runs; when LP says so, K0 or K2 runs and the K0/K2 switch rules apply. */
AdaptiveStepResult KALMAN_ADAPTIVE_Step(AdaptiveEstimator *est, float_point_t I_A, float_point_t V);

/*******************************************************************************
 * Offline run on ctx->data (PC reference, writes the LP log and results CSV)
 ******************************************************************************/

int KALMAN_ADAPTIVE_Run(AdaptiveKalman *ctx);

#ifdef __cplusplus
}
#endif


#endif /* KALMAN_ADAPTIVE_H */