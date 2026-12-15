/**
 ******************************************************************************
 * @file	load_profiler.h
 *
 * @brief	Load Profiler (LP): decides WHEN a Kalman filter should run and with
 * 			which sampling period, from the measured battery current. All public
 * 			Load Profiler functions and types are declared in this header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef LOAD_PROFILER_H
#define LOAD_PROFILER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief	Load Profiler state and configuration
 */
typedef struct {
	float capacity_mAh;				/*!< Battery capacity [mAh] */
	float capacity_As;				/*!< Battery capacity [A*s] */
	float target_dSoC;				/*!< Target SoC change per update [%] */
	float profiler_period;			/*!< Execution period of the profiler [s] */
	float max_sampling_time;		/*!< Maximum allowed sampling time [s] */
	float low_current_threshold;	/*!< Low-current threshold [A] */
	float delta_current_threshold;	/*!< Current-change threshold [A] */

	float   prev_current;			/*!< Previous current sample [A] */
	float   prev_period;			/*!< Previous recommended period [s] */
	float   prev_deltat;			/*!< Previous elapsed time [s] */
	float   soc;					/*!< SoC accumulated since the last update */
	float   delta_t;				/*!< Time elapsed since the last update [s] */
	uint8_t initialized;			/*!< 1 once LP_Init has run */
} load_profiler_t;

/**
 * @brief	Result returned by LP_Execute()
 */
typedef struct {
	float   period;		/*!< Recommended sampling time Ts [s] */
	uint8_t updated;	/*!< 1 if the Kalman filter should run */
	float   soc;		/*!< SoC accumulated since the last update */
	float   deltat;		/*!< Time elapsed since the last update [s] */
	uint8_t wakeup;		/*!< 1 if the current crossed the low threshold upwards */
} load_profiler_result_t;

/**
 * @brief	Reset the profiler runtime state
 * @param	lp: Load Profiler instance
 * @retval	void
 */
void LP_Init(load_profiler_t *lp);

/**
 * @brief	Set the battery capacity
 * @param	lp: Load Profiler instance
 * @param	capacity_mAh: Battery capacity [mAh]
 * @retval	void
 */
void LP_SetCapacity(load_profiler_t *lp, float capacity_mAh);

/**
 * @brief	Set the target SoC change per update
 * @param	lp: Load Profiler instance
 * @param	dSoC_percent: Target SoC change [%]
 * @retval	void
 */
void LP_SetSoCThreshold(load_profiler_t *lp, float dSoC_percent);

/**
 * @brief	Set the period threshold
 * @param	lp: Load Profiler instance
 * @param	period_threshold: Period threshold [s]
 * @retval	void
 */
void LP_SetPeriodThreshold(load_profiler_t *lp, float period_threshold);

/**
 * @brief	Set the profiler execution period
 * @param	lp: Load Profiler instance
 * @param	profiler_period_s: Execution period [s]
 * @retval	void
 */
void LP_SetExecutionPeriod(load_profiler_t *lp, float profiler_period_s);

/**
 * @brief	Set the maximum sampling time
 * @param	lp: Load Profiler instance
 * @param	max_time_s: Maximum sampling time [s]
 * @retval	void
 */
void LP_SetMaxSamplingTime(load_profiler_t *lp, float max_time_s);

/**
 * @brief	Set the low-current threshold
 * @param	lp: Load Profiler instance
 * @param	threshold_A: Low-current threshold [A]
 * @retval	void
 */
void LP_SetLowCurrentThreshold(load_profiler_t *lp, float threshold_A);

/**
 * @brief	Set the current-change threshold
 * @param	lp: Load Profiler instance
 * @param	delta_threshold_A: Current-change threshold [A]
 * @retval	void
 */
void LP_SetDeltaCurrentThreshold(load_profiler_t *lp, float delta_threshold_A);

/**
 * @brief	Run one profiler step and recommend whether/when the filter should run
 * @param	lp: Load Profiler instance
 * @param	I_A: Measured battery current [A]
 * @retval	::load_profiler_result_t decision for this step
 */
load_profiler_result_t LP_Execute(load_profiler_t *lp, float I_A);

#ifdef __cplusplus
}
#endif

#endif /* LOAD_PROFILER_H */
