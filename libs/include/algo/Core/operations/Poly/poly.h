/**
 ******************************************************************************
 * @file	poly.h
 *
 * @brief	Open-circuit voltage (OCV) polynomial evaluation. Evaluates OCV(SoC)
 * 			and its derivative dOCV/dSoC for the active battery cell. All public
 * 			polynomial functions are declared in this header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef OPERATIONS_POLY_POLY_H_
#define OPERATIONS_POLY_POLY_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../Parameters/other/other_parameters.h"

#define POLY_USE_INTERNAL_POW	KALMAN_CONFIG_POLY_USE_INTERNAL_POW	/*!< Use the internal pow() implementation */
#define POLY_USE_PERF			0									/*!< Enable cycle profiling inside poly functions */

/**
 * @brief	Evaluate OCV(SoC) for the active battery cell
 * @param	soc: State of charge [0..1]
 * @param	perf: Pointer that receives the cycle count (0 when profiling is off)
 * @retval	Open-circuit voltage [V]
 */
float_point_t POLY_Eval_SoC(float_point_t soc, int* perf);

/**
 * @brief	Evaluate dOCV/dSoC for the active battery cell
 * @param	soc: State of charge [0..1]
 * @param	perf: Pointer that receives the cycle count (0 when profiling is off)
 * @retval	OCV derivative with respect to SoC
 */
float_point_t POLY_Eval_SoC_Der(float_point_t soc, int* perf);

#ifdef __cplusplus
}
#endif

#endif /* OPERATIONS_POLY_POLY_H_ */
