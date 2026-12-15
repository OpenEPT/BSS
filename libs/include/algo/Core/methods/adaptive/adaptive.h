/**
 ******************************************************************************
 * @file	adaptive.h
 *
 * @brief	Adaptive estimator: a Load-Profiler-driven hybrid that switches
 * 			between Kalman0 (K0) and Kalman2 (K2) depending on the load. All
 * 			public adaptive estimator functions and types are declared in this
 * 			header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef KALMAN_ADAPTIVE_H
#define KALMAN_ADAPTIVE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "../k2/kalman.h"
#include "../k0/kalman0.h"
#include "load_profiler.h"
#include "../../../Parameters/parameters_management.h"
#include "../../../Parameters/battery/batteryparam.h"
#include "../../../Parameters/core/adaptive/adaptive_config.h"
#include "../../../Parameters/other/other_parameters.h"
#include "../../operations/Poly/poly.h"

/**
 * @brief	What ran during one KALMAN_ADAPTIVE_Step() call
 */
typedef enum {
	ADAPTIVE_REGIME_LP    = 0,	/*!< Load Profiler only, no Kalman */
	ADAPTIVE_REGIME_LP_K0 = 1,	/*!< Load Profiler + Kalman0 predict/update */
	ADAPTIVE_REGIME_LP_K2 = 2	/*!< Load Profiler + Kalman2 predict/update */
} adaptive_regime_t;

/**
 * @brief	Complete state of the adaptive estimator
 */
typedef struct {
	const adaptive_config_t *cfg;	/*!< Tuning configuration */
	kalman_t        k2;				/*!< Kalman2 (DP) sub-filter */
	kalman0_t       k0;				/*!< Kalman0 (Rint) sub-filter */
	load_profiler_t lp;				/*!< Load Profiler */

	int           selected_kalman;	/*!< Active filter: 1 = K0, 2 = K2 */
	uint8_t       kalman_changed;	/*!< Re-init the selected filter on its next run */
	float_point_t res_duration;		/*!< Time K2 residual stayed below RES_EXIT_THRESHOLD [s] */
	float_point_t soc;				/*!< Last SoC estimate [0..1] */
	float_point_t T2;				/*!< LP period = Ts of the last Kalman run [s] */
	float_point_t kep;				/*!< LP elapsed time (delta t) [s] */
	int           perf_k0;			/*!< Last K0 cycle count */
	int           perf_k2;			/*!< Last K2 cycle count */
} adaptive_estimator_t;

/**
 * @brief	Result of one KALMAN_ADAPTIVE_Step() call
 */
typedef struct {
	adaptive_regime_t regime;	/*!< What ran in this step */
	float_point_t     soc;		/*!< SoC estimate after the step [0..1] */
	float_point_t     period;	/*!< Ts used by the Kalman (LP period T2) [s] */
	float_point_t     residual;	/*!< Residual of the Kalman that ran, 0 if LP only [V] */
} adaptive_step_result_t;

/**
 * @brief	Initialize the adaptive estimator
 * @param	est: Adaptive estimator instance
 * @param	cfg: Tuning configuration, or NULL for the default (config 1)
 * @param	soc_start: Initial state of charge [0..1]
 * @retval	void
 */
void KALMAN_ADAPTIVE_Init(adaptive_estimator_t *est, const adaptive_config_t *cfg, float_point_t soc_start);

/**
 * @brief	Run one adaptive estimation step
 * @param	est: Adaptive estimator instance
 * @param	I_A: Measured battery current [A] (platform current included)
 * @param	V: Measured terminal voltage [V]
 * @note	Call once every profiler period (from the adaptive config). The Load Profiler always runs;
 * 			when it says so, K0 or K2 runs and the K0/K2 switch rules apply.
 * @retval	::adaptive_step_result_t for this step
 */
adaptive_step_result_t KALMAN_ADAPTIVE_Step(adaptive_estimator_t *est, float_point_t I_A, float_point_t V);

#ifdef __cplusplus
}
#endif

#endif /* KALMAN_ADAPTIVE_H */
