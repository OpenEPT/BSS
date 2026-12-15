/**
 ******************************************************************************
 * @file	kalman0.h
 *
 * @brief	Kalman0 (K0): scalar Kalman filter for the Rint battery model, with
 * 			state x = SoC. All public Kalman0 functions and the filter state
 * 			type are declared in this header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef KALMAN_KALMAN0_H_
#define KALMAN_KALMAN0_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../../operations/Matrix/matrix_types.h"

/**
 * @brief	Kalman0 filter state (scalar Rint model, x = SoC)
 */
typedef struct {
	float_point_t x;			/*!< State of charge */
	float_point_t P;			/*!< Variance of SoC */

	float_point_t H;			/*!< Measurement model: dVOC/dSoC */
	float_point_t Rk;			/*!< Measurement noise variance */

	float_point_t F;			/*!< Discrete model: = 1 for Rint */
	float_point_t B0;			/*!< Discrete input gain: = -(Ts_s / Q_mAh) */
	float_point_t Qk;			/*!< Process noise variance for SoC */

	float_point_t residual;		/*!< Innovation: Vmeas - Vpred */

	double        Ts_s;			/*!< Last Ts used to build B0 [s] */
	double        Q_mAh;		/*!< Last capacity used to build B0 [mAh] */
	uint8_t       model_valid;	/*!< 1 if F/B0 reflect current Ts/Q/region */

	float_point_t r0;			/*!< Internal resistance of the current region */

	uint8_t       use_poly;		/*!< 1 => use POLY_Eval_* for OCV/dVOC */
} kalman0_t;

/**
 * @brief	Initialize the Kalman0 filter
 * @param	k: Kalman0 instance
 * @note	The caller sets x, P and Rk afterwards if needed.
 * @retval	void
 */
void KALMAN0_Init(kalman0_t* k);

/**
 * @brief	Predict step: region search and discrete model update (B0, flags)
 * @param	k: Kalman0 instance
 * @param	I_meas_mA: Measured battery current [mA]
 * @param	Ts_s: Sampling time since the previous step [s]
 * @param	Q_mAh: Battery capacity [mAh]
 * @param	perf: Pointer that receives the cycle count (0 when profiling is off)
 * @retval	1 if the region (and thus the model) changed, 0 otherwise
 */
uint8_t KALMAN0_Predict(kalman0_t* k, float_point_t I_meas_mA, double Ts_s, float_point_t Q_mAh, int* perf);

/**
 * @brief	Update step from a voltage measurement (uses VOC(SoC), dVOC/dSoC, R0)
 * @param	k: Kalman0 instance
 * @param	I_meas_mA: Measured battery current [mA]
 * @param	V_meas: Measured terminal voltage [V]
 * @retval	Updated state of charge [0..1]
 */
float_point_t KALMAN0_Update(kalman0_t* k, float_point_t I_meas_mA, float_point_t V_meas);

#ifdef __cplusplus
}
#endif

#endif /* KALMAN_KALMAN0_H_ */
