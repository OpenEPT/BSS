/**
 * @file    core_parameters.c
 * @brief   Core Parameters: Kalman tuning constants (Q, R, x0, P0) for K0 and K2.
 *          Moved verbatim from parameters_data.c.
 */

#include "core_parameters.h"
#include "../ComplexOperations/Matrix/matrix_types.h"

// Filip: Modified

const  float_point_t  PARAMETERS_KALMAN_INIT_SOC_VARIANCE
__attribute__((section(".kalman_parameters"))) = 4.105065479374013e-12;

// Kalman initial variances and state (DP model)
// const  float_point_t  PARAMETERS_KALMAN_INIT_SOC_VARIANCE
// __attribute__((section(".kalman_parameters"))) = 0.00000277000000000000;
const  float_point_t  PARAMETERS_KALMAN_INIT_VF_VARIANCE
__attribute__((section(".kalman_parameters"))) = 0.0001;
const  float_point_t  PARAMETERS_KALMAN_INIT_VS_VARIANCE
__attribute__((section(".kalman_parameters"))) = 0.00001;
const  float_point_t  PARAMETERS_KALMAN_INIT_MEASUREMENT_VARIANCE
__attribute__((section(".kalman_parameters"))) = 0.00000200000000000000;
// Filip: Modified

const  float_point_t  PARAMETERS_KALMAN_INIT_X[3]
__attribute__((section(".kalman_parameters"))) = { 1.0, 0.00000000000000000000, 0.00000000000000000000 };
// const  float_point_t  PARAMETERS_KALMAN_INIT_X[3]
// __attribute__((section(".kalman_parameters"))) = { 0.99609999999999998543, 0.00000000000000000000, 0.00000000000000000000 };
const  float_point_t  PARAMETERS_KALMAN_INIT_P[3]
__attribute__((section(".kalman_parameters"))) = { 0.00100000000000000002, 0.00100000000000000002, 0.00100000000000000002 };


// Kalman0 (Rint) initial variance/state
  const  float_point_t  PARAMETERS_KALMAN0_INIT_SOC_VARIANCE
__attribute__((section(".kalman_parameters"))) = 1.6420261917496052e-13; // adapted to python code 0.00000277000000000000
  const float_point_t  PARAMETERS_KALMAN0_INIT_X0
__attribute__((section(".kalman_parameters"))) = 1.0; // adapted to python code 0.99609999999999998543
  const float_point_t PARAMETERS_KALMAN0_INIT_P0
__attribute__((section(".kalman_parameters"))) = 0;  // adapted to python code 0.00100000000000000002

