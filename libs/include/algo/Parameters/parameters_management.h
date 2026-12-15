/**
 ******************************************************************************
 * @file	parameters_management.h
 *
 * @brief	Parameters Management: the unified interface the Core algorithms use
 * 			to obtain battery parameters for a given SoC (OCV, R/C regions) and
 * 			the Kalman tuning constants (Q, R, x0, P0). All public parameter
 * 			access functions are declared in this header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_PARAMETERS_MANAGEMENT_H_
#define PARAMETERS_PARAMETERS_MANAGEMENT_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "../Core/operations/Matrix/matrix_types.h"
#include "battery/batteryparam.h"

#define PARAMETERS_USE_PERF		0	/*!< Enable cycle profiling inside parameter functions */

/**
 * @brief	Resistances and capacitances of one SoC region (DP model)
 */
typedef struct {
	float_point_t r0;	/*!< Internal (average) resistance [Ohm] */
	float_point_t rf;	/*!< Fast RC resistance [Ohm] */
	float_point_t rs;	/*!< Slow RC resistance [Ohm] */
	float_point_t cf;	/*!< Fast RC capacitance [F] */
	float_point_t cs;	/*!< Slow RC capacitance [F] */
} parameters_t;

/**
 * @brief	Initialize the parameters module (resets the region search state)
 * @retval	0 on success
 */
uint8_t PARAMETERS_Init();

/**
 * @brief	Get the open-circuit voltage for a SoC (lookup-table path)
 * @param	soc: State of charge [0..1]
 * @param	perf: Pointer that receives the cycle count
 * @retval	Open-circuit voltage [V]
 */
float_point_t PARAMETERS_GetOCV(float_point_t soc, int* perf);

/**
 * @brief	Get dOCV/dSoC for a SoC (lookup-table path)
 * @param	soc: State of charge [0..1]
 * @param	perf: Pointer that receives the cycle count
 * @retval	OCV derivative with respect to SoC
 */
float_point_t PARAMETERS_GetOCVDer(float_point_t soc, int* perf);

/**
 * @brief	Get the R/C parameters for a SoC, always writing the output
 * @param	soc: State of charge [0..1]
 * @param	parameter: Pointer that receives the R/C parameters
 * @retval	void
 */
void PARAMETERS_GetReistanceCapacitanceAlways(float_point_t soc, parameters_t* parameter);

/**
 * @brief	Get the R/C parameters for a SoC and report whether the region changed
 * @param	soc: State of charge [0..1]
 * @param	parameter: Pointer that receives the R/C parameters
 * @param	perf: Pointer that receives the cycle count
 * @retval	1 if the region (or the values) changed, 0 otherwise
 */
uint8_t PARAMETERS_GetReistanceCapacitance(float_point_t soc, parameters_t* parameter, int* perf);

/**
 * @brief	Get the K0 lumped resistance for a SoC and report region change
 * @param	soc: State of charge [0..1]
 * @param	resistance: Pointer that receives the resistance [Ohm]
 * @param	perf: Pointer that receives the cycle count
 * @retval	1 if the region changed, 0 otherwise
 */
uint8_t PARAMETERS_GetReistanceK0(float_point_t soc, float_point_t* resistance, int* perf);

/**
 * @brief	Compute the process variance contribution of an RC branch
 * @param	R: Branch resistance [Ohm]
 * @param	C: Branch capacitance [F]
 * @param	Ts: Sampling time [s]
 * @param	I: Branch current [A]
 * @retval	Variance of the RC branch voltage
 */
float_point_t PARAMETERS_ComputeVarianceU(float_point_t R, float_point_t C, float_point_t Ts, float_point_t I);

/**
 * @brief	Convert a target SoC deviation to a variance
 * @param	target_soc: Target SoC deviation [%]
 * @retval	Variance (sigma^2)
 */
float_point_t PARAMETERS_SocDeviationAndVariance(float_point_t target_soc);

#ifdef __cplusplus
}
#endif

#endif /* PARAMETERS_PARAMETERS_MANAGEMENT_H_ */
