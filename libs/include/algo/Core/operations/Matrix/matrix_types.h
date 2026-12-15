/**
 ******************************************************************************
 * @file	matrix_types.h
 *
 * @brief	Common types and build-time configuration for the matrix operations:
 * 			the floating-point type (::float_point_t), the matrix container
 * 			(::matrix_t) and the operation status codes (::matrix_status_t).
 *
 * @author	OpenEPT team
 * @date	May 2024
 ******************************************************************************
 */

#ifndef MATRIX_TYPES_H_
#define MATRIX_TYPES_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

#ifdef STM32_BUILD
#include "main.h"
#endif

//#define USE_INLINE

#ifdef USE_INLINE
#define INLINE inline __attribute__((always_inline))
#else
#define INLINE
#endif

#define USE_COUNTER_INSIDE_FUNCTIONS	0	/*!< Clock cycle counting inside functions (perf testing) */
#define USE_FOR_LOOP_INSIDE_FUNCTIONS	1	/*!< Use for-loops (1) or unrolled code (0) inside functions */
#define FLOAT_POINT_IS_DOUBLE			1	/*!< ::float_point_t is double (1) or float (0) */

#define MAX_ROWS	3	/*!< Maximum matrix rows (must stay 3) */
#define MAX_COLS	3	/*!< Maximum matrix columns (must stay 3) */

#if FLOAT_POINT_IS_DOUBLE
typedef double float_point_t;	/*!< Floating-point type used across the library */
#else
typedef float float_point_t;	/*!< Floating-point type used across the library */
#endif //FLOAT_POINT_IS_DOUBLE

/**
 * @brief	Matrix operation return status
 */
typedef enum {
	MATRIX_SUCCESS,						/*!< Operation successful */
	MATRIX_ERROR_DIMENSION_MISMATCH,	/*!< Operand dimensions do not match */
	MATRIX_ERROR_INVERSION,				/*!< Inversion failed */
	MATRIX_ERROR_NOT_SQUARE_MATRIX,		/*!< Matrix is not square */
	MATRIX_ERROR_SINGULAR_MATRIX,		/*!< Matrix is singular */
	MATRIX_ERROR_DIVIDE_BY_ZERO			/*!< Division by zero */
} matrix_status_t;

/**
 * @brief	Dense matrix container (up to MAX_ROWS x MAX_COLS)
 */
typedef struct {
	uint32_t      rows;						/*!< Number of used rows */
	uint32_t      cols;						/*!< Number of used columns */
	float_point_t data[MAX_ROWS][MAX_COLS];	/*!< Row-major element storage */
} matrix_t;

#ifdef __cplusplus
}
#endif

#endif /* MATRIX_TYPES_H_ */
