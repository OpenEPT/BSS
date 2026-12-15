/**
 ******************************************************************************
 * @file	other_parameters.h
 *
 * @brief	Other Parameters: implementation switches, measurement noise and
 * 			platform constants.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_OTHER_PARAMETERS_H_
#define PARAMETERS_OTHER_PARAMETERS_H_

#define KALMAN_CONFIG_POLY_USE_LOOKUPTABLE	0	/*!< 1: OCV from lookup table, 0: OCV from polynomial */
#define KALMAN_CONFIG_POLY_USE_INTERNAL_POW	1	/*!< 1: internal pow(), 0: math.h pow() */

#define PARAMETERS_CONFIG_USE_RAW_OCV		1	/*!< Use raw OCV data */
#define PARAMETERS_CONFIG_USE_LOOK_UP_TABLE	KALMAN_CONFIG_POLY_USE_LOOKUPTABLE	/*!< OCV lookup-table selector */

/* Default: do not use the lookup table unless explicitly enabled (or -D at compile time). */
#ifndef PARAMETERS_CONFIG_USE_LOOK_UP_TABLE
#define PARAMETERS_CONFIG_USE_LOOK_UP_TABLE	0
#endif

#define CURRENT_NOISE_VARIANCE	0.000002f	/*!< Current measurement noise variance [A^2] */
#define VOLTAGE_NOISE_VARIANCE	0.000002f	/*!< Voltage measurement noise variance [V^2] */

#define PLATFORM_CURRENT_MA		10.0f		/*!< Platform (board) quiescent current [mA] */

#endif /* PARAMETERS_OTHER_PARAMETERS_H_ */
