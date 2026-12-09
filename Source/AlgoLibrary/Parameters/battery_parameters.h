/**
 * @file    battery_parameters.h
 * @brief   Battery Parameters: everything that changes when the cell changes.
 *          Data is in battery_parameters.c (was parameters_data.c).
 *          (was Operations/Parameters/parameters_config.h + row indices from
 *          parameters.h + capacity from Adaptive/adaptive.h)
 */

#ifndef PARAMETERS_BATTERY_PARAMETERS_H_
#define PARAMETERS_BATTERY_PARAMETERS_H_

/* Capacity */
#define BATTERY_CAPACITY_mAh      457.0f                /* [mAh] */

/* OCV table / polynomial sizes */
#define PARAMETERS_CONFIG_OCV_SIZE 1000
#define PARAMETERS_CONFIG_OCV_POLY_ORDER 15
#define PARAMETERS_BATTERY_REGION_NUMBER 22

// Filip: Modified
#define PARAMETERS_BATTERY_REGION_NUMBER_DOD 20
#define PARAMETERS_CONFIG_OCV_POLY_ORDERED 11
#define PARAMETERS_CONFIG_OCV_DERIV_POLY_ORDERED 10

/* Rows of PARAMETERS_BATTERY */
// Filip: Modified
#define DoD_ROW 0
#define R_SLOW_ROW 2
#define C_SLOW_ROW 3
#define R_FAST_ROW 4
#define C_FAST_ROW 5
#define R_AVERAGE_ROW 6

#endif /* PARAMETERS_BATTERY_PARAMETERS_H_ */
