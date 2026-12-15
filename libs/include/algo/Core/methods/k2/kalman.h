/**
 ******************************************************************************
 * @file	kalman.h
 *
 * @brief	Kalman2 (K2): Kalman filter for the dual-polarization (DP) battery
 * 			model, with state x = [SoC, v1, v2]^T. All public Kalman2 functions
 * 			and the filter state type are declared in this header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef KALMAN_KALMAN_H_
#define KALMAN_KALMAN_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "../../operations/Matrix/matrix_v2.h"
#include "../../operations/Matrix/matrix_types.h"
#include "../../../Parameters/parameters_management.h"	/* parameters_t */

/** @brief OCV(SoC) hook used when the polynomial is not used */
typedef float_point_t (*ocv_func_t)(float_point_t soc);
/** @brief dVOC/dSoC hook used when the polynomial is not used */
typedef float_point_t (*dvoc_func_t)(float_point_t soc);

/**
 * @brief	Kalman2 filter state (DP model, x = [SoC, v1, v2]^T)
 */
typedef struct {
	matrix_t x;				/*!< State vector (3x1) */
	matrix_t P;				/*!< State covariance (3x3) */
	matrix_t H;				/*!< Measurement model (1x3) */
	matrix_t Rk;			/*!< Measurement noise (1x1) */

	matrix_t F;				/*!< Discrete state matrix (3x3) */
	matrix_t Ft;			/*!< Transpose of F, pre-built (3x3) */
	matrix_t B;				/*!< Discrete input matrix (3x1) */
	matrix_t Qk;			/*!< Process noise, diagonal (3x3) */

	matrix_t FP;			/*!< Reusable scratch: F*P (3x3) */
	matrix_t FP_Ft;			/*!< Reusable scratch: F*P*Ft (3x3) */
	matrix_t Bu;			/*!< Reusable scratch: B*u (3x1) */

	float_point_t residual;	/*!< Innovation: Vmeas - Vpred */

	double  Ts_s;			/*!< Sampling time used to build F, B [s] */
	double  Q_mAh;			/*!< Capacity used to build B [mAh] */
	uint8_t model_valid;	/*!< 1 if F/B/Qk/Ft reflect current params */

	parameters_t params;	/*!< Per-instance cached region R/C (Predict -> Update) */
} kalman_t;

/**
 * @brief	Initialize the Kalman2 filter
 * @param	k: Kalman2 instance
 * @note	The caller sets x, P and Rk afterwards if needed.
 * @retval	void
 */
void KALMAN_Init(kalman_t* k);

/**
 * @brief	Predict step: region search and discrete model (F, B, Qk, Ft) update
 * @param	k: Kalman2 instance
 * @param	I_meas_mA: Measured battery current [mA]
 * @param	Ts_s: Sampling time since the previous step [s]
 * @param	Q_mAh: Battery capacity [mAh]
 * @param	perf: Pointer that receives the cycle count (0 when profiling is off)
 * @retval	1 if the region (and thus the model) changed, 0 otherwise
 */
uint8_t KALMAN_Predict(kalman_t* k, float_point_t I_meas_mA, float_point_t Ts_s, float_point_t Q_mAh, int* perf);

/**
 * @brief	Update step from a voltage measurement
 * @param	k: Kalman2 instance
 * @param	I_meas_mA: Measured battery current [mA]
 * @param	V_meas: Measured terminal voltage [V]
 * @retval	Updated state of charge [0..1]
 */
float_point_t KALMAN_Update(kalman_t* k, float_point_t I_meas_mA, float_point_t V_meas);

#ifdef __cplusplus
}
#endif

#endif /* KALMAN_KALMAN_H_ */
