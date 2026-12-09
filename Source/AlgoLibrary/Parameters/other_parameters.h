/**
 * @file    other_parameters.h
 * @brief   Other Parameters: implementation switches, measurement noise and platform.
 *          (was Kalman/kalman_config.h + part of Operations/Parameters/parameters_config.h
 *          + part of Adaptive/adaptive.h)
 */

#ifndef PARAMETERS_OTHER_PARAMETERS_H_
#define PARAMETERS_OTHER_PARAMETERS_H_

/* Implementation */
#define KALMAN_CONFIG_POLY_USE_LOOKUPTABLE 0 //If 1 is set use lookup table for poly. Othervise, use math calculation for poly
#define KALMAN_CONFIG_POLY_USE_INTERNAL_POW 1	//If 1 is set use interl pow, othervise use math.h pow

#define PARAMETERS_CONFIG_USE_RAW_OCV 1
#define PARAMETERS_CONFIG_USE_LOOK_UP_TABLE KALMAN_CONFIG_POLY_USE_LOOKUPTABLE

// Default: do not use lookup table unless explicitly enabled (or -D at compile time)
#ifndef PARAMETERS_CONFIG_USE_LOOK_UP_TABLE
#define PARAMETERS_CONFIG_USE_LOOK_UP_TABLE 0
#endif

/* Noise */
#define CURRENT_NOISE_VARIANCE    0.000002f             /* [A^2] */
#define VOLTAGE_NOISE_VARIANCE    0.000002f             /* [V^2] */

/* Platform */
#define PLATFORM_CURRENT_MA       10.0f                 /* [mA] */

#endif /* PARAMETERS_OTHER_PARAMETERS_H_ */
