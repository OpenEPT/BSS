/**
 ******************************************************************************
 * @file	k2_config.h
 *
 * @brief	Kalman2 configuration descriptor. A "config" is one named set of
 * 			tuning parameters (process/measurement variances, period, initial
 * 			covariance) for K2; concrete configs live in core/k2/configs/
 * 			(config 1 is the default), the same way battery cells live in
 * 			battery/cells/.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_CORE_K2_K2_CONFIG_H_
#define PARAMETERS_CORE_K2_K2_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../Core/operations/Matrix/matrix_types.h"	/* float_point_t */

/**
 * @brief	Kalman2 (dual-polarization) configuration
 */
typedef struct {
	const char   *name;				/*!< Config name */
	float_point_t ts_s;			/*!< Step time passed to predict [s] */
	float_point_t target_soc_var;	/*!< Target SoC deviation -> Q[SoC] */
	float_point_t q_vf;				/*!< Fast-voltage process variance Q[v1] */
	float_point_t q_vs;				/*!< Slow-voltage process variance Q[v2] */
	float_point_t r_meas;			/*!< Measurement noise variance R */
	float_point_t p0[3];			/*!< Initial covariance diagonal P0 */
} k2_config_t;

/**
 * @brief	Get the default Kalman2 config (config 1)
 * @retval	Pointer to the default ::k2_config_t
 */
const k2_config_t *K2_CONFIG_Default(void);

extern const k2_config_t K2_CONFIG_1;	/*!< Project default K2 configuration */
extern const k2_config_t K2_CONFIG_2;	/*!< K2 tuned for max deviation < 1% on HP/MP (100 ms) */

#ifdef __cplusplus
}
#endif

#endif /* PARAMETERS_CORE_K2_K2_CONFIG_H_ */
