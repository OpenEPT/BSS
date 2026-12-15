/**
 ******************************************************************************
 * @file	cc_config.h
 *
 * @brief	Coulomb Counter configuration descriptor. A "config" is one named set
 * 			of tuning parameters for the method; concrete configs live in
 * 			core/cc/configs/ (config 1 is the project default), the same way
 * 			battery cells live in battery/cells/.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_CORE_CC_CC_CONFIG_H_
#define PARAMETERS_CORE_CC_CC_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../Core/operations/Matrix/matrix_types.h"	/* float_point_t */

/**
 * @brief	Coulomb Counter configuration
 */
typedef struct {
	const char   *name;				/*!< Config name */
	float_point_t ts_s;			/*!< Step time passed to the counter [s] */
} cc_config_t;

/**
 * @brief	Get the default Coulomb Counter config (config 1)
 * @retval	Pointer to the default ::cc_config_t
 */
const cc_config_t *CC_CONFIG_Default(void);

extern const cc_config_t CC_CONFIG_1;	/*!< Project default CC configuration */

#ifdef __cplusplus
}
#endif

#endif /* PARAMETERS_CORE_CC_CC_CONFIG_H_ */
