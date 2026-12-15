/**
 ******************************************************************************
 * @file	adaptive_config.h
 *
 * @brief	Adaptive estimator configuration descriptor. A "config" is one named
 * 			set of tuning parameters (hybrid K0/K2 variances and the K0<->K2
 * 			switching thresholds) for the adaptive method; concrete configs live
 * 			in core/adaptive/configs/ (config 1 is the default), the same way
 * 			battery cells live in battery/cells/.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_CORE_ADAPTIVE_ADAPTIVE_CONFIG_H_
#define PARAMETERS_CORE_ADAPTIVE_ADAPTIVE_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../Core/operations/Matrix/matrix_types.h"	/* float_point_t */

/**
 * @brief	Adaptive estimator configuration
 */
typedef struct {
	const char   *name;					/*!< Config name */

	float_point_t k2_target_soc_var;	/*!< K2-hybrid target SoC deviation -> Q[SoC] */
	float_point_t k2_q_vf;				/*!< K2-hybrid fast-voltage variance */
	float_point_t k2_q_vs;				/*!< K2-hybrid slow-voltage variance */
	float_point_t k2_r_meas;			/*!< K2 measurement noise variance */

	float_point_t k0_target_soc_var;	/*!< K0-hybrid target SoC deviation -> Q[SoC] */
	float_point_t k0_r_meas;			/*!< K0 measurement noise variance */

	float_point_t k2_entry_current_thr;	/*!< Current to switch K0 -> K2 [A] */
	float_point_t res_exit_threshold;	/*!< K2 residual threshold to leave K2 [A] */
	float_point_t res_duration_limit;	/*!< Time below the residual threshold before leaving K2 [s] */

	/* Load Profiler */
	float_point_t lp_target_dsoc;		/*!< Target SoC change per update [%] */
	float_point_t lp_period_threshold;	/*!< Period threshold [s] */
	float_point_t lp_profiler_period;	/*!< Profiler execution period [s] */
	float_point_t lp_max_sampling_time;	/*!< Maximum sampling time [s] */
	float_point_t lp_low_current_thr;	/*!< Low-current threshold [A] */
} adaptive_config_t;

/**
 * @brief	Get the default adaptive config (config 1)
 * @retval	Pointer to the default ::adaptive_config_t
 */
const adaptive_config_t *ADAPTIVE_CONFIG_Default(void);

extern const adaptive_config_t ADAPTIVE_CONFIG_1;	/*!< Project default adaptive configuration */

#ifdef __cplusplus
}
#endif

#endif /* PARAMETERS_CORE_ADAPTIVE_ADAPTIVE_CONFIG_H_ */
