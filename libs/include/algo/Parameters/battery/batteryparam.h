/**
 ******************************************************************************
 * @file	batteryparam.h
 *
 * @brief	Battery parameters interface. A "cell" is one physical battery: its
 * 			OCV polynomial/table, R/C per SoC region, Rint regions and capacity.
 * 			Concrete cells live in battery/cells/ and each defines one
 * 			::battery_cell_t. The rest of the code never touches a cell's arrays
 * 			directly; it reads the ACTIVE cell through BATTERYPARAM_Active().
 *
 * 			Selection is runtime but meant to be set per instance BEFORE a step
 * 			(it must not change mid-run). Because the algorithms run one step to
 * 			completion before the next, each instance may set its own cell at the
 * 			top of its step, so several instances with different batteries can
 * 			coexist (e.g. two Coulomb Counters with two different cells).
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef PARAMETERS_BATTERY_BATTERYPARAM_H_
#define PARAMETERS_BATTERY_BATTERYPARAM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "../../Core/operations/Matrix/matrix_types.h"	/* float_point_t */

/* --- Layout contract shared by every cell --------------------------------- */
#define BATTERY_RC_ROWS		7		/*!< Rows of the DP R/C table */
#define BATTERY_RINT_ROWS	3		/*!< Rows of the K0 Rint table */

#define DoD_ROW			0		/*!< R/C table row: region index */
#define R_SLOW_ROW		2		/*!< R/C table row: slow resistance */
#define C_SLOW_ROW		3		/*!< R/C table row: slow capacitance */
#define R_FAST_ROW		4		/*!< R/C table row: fast resistance */
#define C_FAST_ROW		5		/*!< R/C table row: fast capacitance */
#define R_AVERAGE_ROW	6		/*!< R/C table row: average/internal resistance */

/** @brief Index the flattened DP R/C table (row-major). */
#define BATTERY_RC(cell, row, col)   ((cell)->rc_rows[(uint32_t)(row) * (cell)->rc_regions + (uint32_t)(col)])
/** @brief Index the flattened K0 Rint table (row-major). */
#define BATTERY_RINT(cell, row, col) ((cell)->rint_rows[(uint32_t)(row) * (cell)->rint_regions + (uint32_t)(col)])

/**
 * @brief	Battery cell descriptor: all parameters of one physical battery
 */
typedef struct {
	const char   *name;				/*!< Human-readable cell name */
	float_point_t capacity_mAh;		/*!< Capacity [mAh] */

	const float_point_t *ocv_poly;			/*!< OCV polynomial coeffs, descending powers */
	uint32_t             ocv_poly_n;		/*!< Number of OCV polynomial coeffs */
	const float_point_t *ocv_poly_der;		/*!< OCV derivative polynomial coeffs */
	uint32_t             ocv_poly_der_n;	/*!< Number of OCV derivative coeffs */

	const float *ocv_lut_soc;		/*!< Optional OCV table: SoC axis (NULL if unused) */
	const float *ocv_lut_v;			/*!< Optional OCV table: OCV values */
	const float *ocv_lut_dv;		/*!< Optional OCV table: dOCV/dSoC values */
	uint32_t     ocv_lut_n;			/*!< OCV table length */

	const float_point_t *rc_rows;		/*!< DP R/C table, BATTERY_RC_ROWS x rc_regions */
	uint32_t             rc_regions;	/*!< Number of DP R/C regions */
	const float_point_t *rint_rows;		/*!< K0 Rint table, BATTERY_RINT_ROWS x rint_regions */
	uint32_t             rint_regions;	/*!< Number of K0 Rint regions */
} battery_cell_t;

/**
 * @brief	Select the battery to use for the following steps
 * @param	cell: Cell to activate, or NULL to fall back to the default cell
 * @retval	void
 */
void BATTERYPARAM_SetActive(const battery_cell_t *cell);

/**
 * @brief	Get the currently active cell
 * @retval	Pointer to the active ::battery_cell_t (never NULL)
 */
const battery_cell_t *BATTERYPARAM_Active(void);

/**
 * @brief	Get the built-in default cell
 * @retval	Pointer to the default ::battery_cell_t
 */
const battery_cell_t *BATTERYPARAM_Default(void);

#ifdef __cplusplus
}
#endif

#endif /* PARAMETERS_BATTERY_BATTERYPARAM_H_ */
