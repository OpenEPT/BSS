/**
 ******************************************************************************
 * @file	k0_config.h
 *
 * @brief	Kalman0 configuration descriptor. A "config" is one named set of
 * 			tuning parameters (variances, period, initial covariance) for K0;
 * 			concrete configs live in core/k0/configs/ (config 1 is the default),
 * 			the same way battery cells live in battery/cells/.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_CORE_K0_K0_CONFIG_H_
#define PARAMETERS_CORE_K0_K0_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../Core/operations/Matrix/matrix_types.h"	/* float_point_t */

/**
 * @brief	Kalman0 (Rint) configuration
 */
typedef struct {
	const char   *name;				/*!< Config name */
	float_point_t ts_s;			/*!< Step time passed to predict [s] */
	float_point_t target_soc_var;	/*!< Target SoC deviation -> process variance Q */
	float_point_t r_meas;			/*!< Measurement noise variance R */
	float_point_t p0;				/*!< Initial SoC covariance P0 */
} k0_config_t;

/**
 * @brief	Get the default Kalman0 config (config 1)
 * @retval	Pointer to the default ::k0_config_t
 */
const k0_config_t *K0_CONFIG_Default(void);

extern const k0_config_t K0_CONFIG_1;	/*!< Project default K0 configuration */
extern const k0_config_t K0_CONFIG_2;	/*!< K0 tuned for max deviation < 1% on HP/MP (100 ms) */

#ifdef __cplusplus
}
#endif

#endif /* PARAMETERS_CORE_K0_K0_CONFIG_H_ */
