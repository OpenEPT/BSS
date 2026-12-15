/**
 ******************************************************************************
 * @file	openept_algo.h
 *
 * @brief	Public, method-agnostic interface of the OpenEPT SoC algorithms.
 *
 * 			This is the ONLY header shipped with the prebuilt library. The
 * 			caller (e.g. the BSS simulator) does not know which estimation
 * 			method runs, nor its state: every algorithm is reached through the
 * 			same opaque handle and the same functions.
 *
 * 			The library publishes a registry of algorithms (OPENEPT_ALGO_Count /
 * 			OPENEPT_ALGO_Get). Each entry has a name and the same functions
 * 			(create / reset / step / destroy), so any caller-side algorithm
 * 			with the same signature can sit next to them.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef OPENEPT_ALGO_H_
#define OPENEPT_ALGO_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define OPENEPT_ALGO_API_VERSION	1u	/*!< Bumped on any change of this header */

/**
 * @brief	Battery parameters from the shared parameter base (BSS-DataStorage:
 * 			inputs/battery/ocv_poly_10.csv and parameters.csv), given at create.
 * 			Every field is optional: 0 / NULL keeps the algorithm's built-in value.
 * 			The arrays are copied; they need not outlive the create call.
 */
typedef struct {
	double        capacity_mAh;		/*!< Battery capacity [mAh] */

	const double *ocv_poly;			/*!< OCV(SoC) polynomial, highest power first, SoC in [0..1] */
	uint32_t      ocv_poly_n;		/*!< Number of coefficients (order + 1) */

	uint32_t      regions;			/*!< Number of R/C regions (rows of parameters.csv) */
	const double *region_soc_pct;	/*!< Upper SoC of each region [%], descending ("DoD [%]" column) */
	const double *r_slow;			/*!< [Ohm] */
	const double *c_slow;			/*!< [F] */
	const double *r_fast;			/*!< [Ohm] */
	const double *c_fast;			/*!< [F] */
	const double *r_series;			/*!< Series resistance [Ohm] ("R Average" column) */
} openept_algo_params_t;

/** @brief Measurements handed to one execution of the algorithm */
typedef struct {
	double current_A;		/*!< Measured battery current at this execution [A], > 0 = discharge */
	double current_avg_A;	/*!< Mean measured current since the previous execution [A] */
	double voltage_V;		/*!< Measured terminal voltage [V] */
	double dt_s;			/*!< Time since the previous execution [s] */
} openept_algo_input_t;

/** @brief Result of one execution */
typedef struct {
	double   soc;			/*!< State of charge after this execution [0..1] */
	double   soh;			/*!< State of health [0..1] (0 until implemented) */
	uint8_t  level;			/*!< Work done in this execution: 0 = light, higher = heavier.
								 Meaning is internal to the algorithm; use it only to
								 tell executions apart (plots, logs). */
	uint32_t exec_time_us;	/*!< Execution time of this step on the target MCU [us] */
} openept_algo_output_t;

/**
 * @brief	One algorithm: a name and the same set of functions for every
 * 			algorithm. The state behind the void pointer is private to it.
 *
 * 			A user algorithm is written by filling in this structure; the
 * 			simulator treats it exactly like an algorithm from the library.
 */
typedef struct {
	const char *name;		/*!< Display name (shown in the algorithm list) */

	/** Allocate and initialise a state. @p params may be NULL (defaults). */
	void *(*create)(const openept_algo_params_t *params, double soc_start);
	/** Restart from @p soc_start, keeping the parameters given at create. */
	void  (*reset)(void *state, double soc_start);
	/** One execution. */
	void  (*step)(void *state, const openept_algo_input_t *in, openept_algo_output_t *out);
	/** Name of execution level @p level for logs, or NULL. */
	const char *(*level_name)(uint8_t level);
	/** Free the state. */
	void  (*destroy)(void *state);
} openept_algo_desc_t;

/** @brief Number of algorithms in the library */
uint32_t OPENEPT_ALGO_Count(void);

/** @brief Algorithm @p index (0 .. Count-1), NULL if out of range */
const openept_algo_desc_t *OPENEPT_ALGO_Get(uint32_t index);

#ifdef __cplusplus
}
#endif

#endif /* OPENEPT_ALGO_H_ */
