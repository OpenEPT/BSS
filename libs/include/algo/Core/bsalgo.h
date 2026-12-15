/**
 ******************************************************************************
 * @file	bsalgo.h
 *
 * @brief	OpenEPT Battery-State Algorithm wrapper. It is the single, stable
 * 			interface that higher layers call, independent of which estimation
 * 			method runs underneath. The input interface (Update) and the output
 * 			interface (Get) are declared in this header file.
 *
 * 			The API is instance based: every call takes an ::openept_bsalgo_t
 * 			handle, so several instances - even running different methods or
 * 			different batteries - can run in parallel in the same program.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef CORE_BSALGO_H_
#define CORE_BSALGO_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Brings in the method state types (coulomb_counter_t, kalman0_t, kalman_t,
 * adaptive_estimator_t) and all parameter macros used for initialization. */
#include "methods/cc/coulomb_counter.h"
#include "methods/adaptive/adaptive.h"
#include "../Parameters/battery/batteryparam.h"

/**
 * @brief	Estimation method an instance runs
 */
typedef enum {
	OPENEPT_BSALGO_CC = 0,		/*!< Coulomb Counter */
	OPENEPT_BSALGO_K0,			/*!< kalman0_t (Rint model) */
	OPENEPT_BSALGO_K2,			/*!< Kalman2 (dual-polarization) */
	OPENEPT_BSALGO_ADAPTIVE		/*!< Adaptive (K0/K2 + Load Profiler) */
} openept_bsalgo_method_t;

/**
 * @brief	Battery state returned by the output interface
 */
typedef struct {
	float soc;	/*!< State of charge [0..1] */
	float soh;	/*!< State of health [0..1] (placeholder: no estimator yet) */
} openept_batstate_t;

/**
 * @brief	One estimator instance
 *
 * 			Treat the fields as opaque; create as many as needed. Each instance
 * 			owns its battery cell, so instances with different cells (e.g. two
 * 			Coulomb Counters on two batteries) can run in parallel.
 */
typedef struct {
	openept_bsalgo_method_t method;			/*!< Selected method */
	const battery_cell_t   *cell;			/*!< Battery used by this instance */
	union {
		coulomb_counter_t    cc;				/*!< State when method == CC */
		kalman0_t           k0;				/*!< State when method == K0 */
		kalman_t            k2;				/*!< State when method == K2 */
		adaptive_estimator_t ad;				/*!< State when method == ADAPTIVE */
	} inst;									/*!< Active method state */
	float soc;								/*!< Latest state of charge [0..1] */
	float soh;								/*!< Latest state of health [0..1] */
	float ts_s;								/*!< Call period for this instance, from the config [s];
												 read it to know how often to call Update */
} openept_bsalgo_t;

/**
 * @brief	Initialize an estimator instance
 * @param	h: Instance handle
 * @param	method: Estimation method to run. See ::openept_bsalgo_method_t
 * @param	cell: Battery to use, or NULL for the built-in default cell
 * @param	config: Method configuration (cc_config_t / k0_config_t / k2_config_t /
 * 			adaptive_config_t for the chosen method), or NULL for that method's
 * 			default (config 1)
 * @param	soc_start: Initial state of charge (fraction, 1.0 = full)
 * @note	The capacity is taken from the battery cell and the tuning (variances,
 * 			step time) from the config; neither is hard-coded here. The cell and
 * 			config are fixed for the instance's lifetime (chosen here, before running).
 * @retval	void
 */
void OPENEPT_BSAlgo_Init(openept_bsalgo_t *h, openept_bsalgo_method_t method, const battery_cell_t *cell, const void *config, float soc_start);

/**
 * @brief	Input interface: feed one measurement and advance the estimate
 * @param	h: Instance handle
 * @param	voltage: Terminal voltage [V]
 * @param	current: Battery current [A], current > 0 = discharge
 * @retval	void
 */
void OPENEPT_BSAlgo_Update(openept_bsalgo_t *h, float voltage, float current);

/**
 * @brief	Output interface: read the latest battery state
 * @param	h: Instance handle
 * @param	state: Pointer to structure that receives the state
 * @retval	void
 */
void OPENEPT_BSAlgo_Get(openept_bsalgo_t *h, openept_batstate_t *state);

#ifdef __cplusplus
}
#endif

#endif /* CORE_BSALGO_H_ */
