/**
 * @file    core_parameters.h
 * @brief   Core Parameters: how and when the Core algorithms run
 *          (periods, Load Profiler, adaptive switching, Kalman tuning).
 *          Kalman init constants (Q, R, x0, P0) are in core_parameters.c.
 *          (#defines moved from Adaptive/adaptive.h, values unchanged)
 */

#ifndef PARAMETERS_CORE_PARAMETERS_H_
#define PARAMETERS_CORE_PARAMETERS_H_

/* Signal */
#define BASE_SAMPLING_TIME        0.01f                 /* [s] */

/* Algorithm durations */
#define K0_ALGORITHM_DURATION_MS  1.5f                  /* [ms] */
#define K2_ALGORITHM_DURATION_MS  5.0f                  /* [ms] */
#define CC_ALGORITHM_DURATION_MS  0.01f                 /* [ms] */

/* K2 variances */
#define K2_Q_VF                   0.0001f               /* Variance of voltage error in K2 */
#define K2_Q_VS                   1e-5f                 /* Variance of SoC error in K2 */
#define K2_Q_VF_H                 1e-1f                 /* Variance of voltage error in K2-Hybrid */
#define K2_Q_VS_H                 1e-2f                 /* Variance of SoC error in K2-Hybrid */

/* SoC variances */
#define TARGET_SOC_VAR_K2_H       0.02f                 /* Target SoC variance for K2-Hybrid */
#define TARGET_SOC_VAR_K0_H       0.05f                 /* Target SoC variance for K0-Hybrid */

/* Execution periods */
#define K0_EXECUTION_PERIOD       0.01f                 /* [s] */
#define K2_EXECUTION_PERIOD       0.55f                 /* [s] */

/* LoadProfiler */
#define LP_TARGET_DSOC            0.5f                  /* [%] */
#define LP_PROFILER_PERIOD        0.03f                 /* [s] */
#define LP_MAX_SAMPLING_TIME      85.0f                 /* [s] */
#define LP_LOW_CURRENT_THR        0.02f                 /* [A] */
#define LP_DELTA_T_THR            0.5f                  /* [s] */

/* Hybrid logic */
#define MAX_SYSTEM_CURRENT        5.0f                  /* [A] */
#define K2_ENTRY_CURRENT_THR      0.2f                  /* [A] */
#define RES_EXIT_THRESHOLD        0.02f                 /* [A] */
#define RES_DURATION_LIMIT        200.0f                /* [s] */

#endif /* PARAMETERS_CORE_PARAMETERS_H_ */
