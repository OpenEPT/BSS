/**
 ******************************************************************************
 * @file	matrix_v2.h
 *
 * @brief	Optimized fixed-size (3x3 / 3x1 / 1x3) matrix operations. Operands
 * 			are passed as raw addresses (uintptr_t) to avoid pointer aliasing
 * 			overhead. All public optimized matrix functions are declared here.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef OPERATIONS_MATRIX_MATRIX_V2_H_
#define OPERATIONS_MATRIX_MATRIX_V2_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "matrix_types.h"

/**
 * @brief	Set all elements of a matrix to zero
 * @param	M: Matrix to clear
 * @retval	void
 */
void MATRIX_Zero(matrix_t* M);

/**
 * @brief	Add two 3x3 matrices
 * @param	mat1Addr: Address of the first 3x3 operand
 * @param	mat2Addr: Address of the second 3x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_add_3x3(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Add two 3x1 vectors
 * @param	mat1Addr: Address of the first 3x1 operand
 * @param	mat2Addr: Address of the second 3x1 operand
 * @param	resultAddr: Address of the 3x1 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_add_3x1(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Subtract two 3x3 matrices (mat1 - mat2)
 * @param	mat1Addr: Address of the first 3x3 operand
 * @param	mat2Addr: Address of the second 3x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_subtract_3x3(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Multiply two 3x3 matrices
 * @param	mat1Addr: Address of the first 3x3 operand
 * @param	mat2Addr: Address of the second 3x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_multiply_3x3(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Multiply a 3x3 matrix by a 3x1 vector
 * @param	mat1Addr: Address of the 3x3 operand
 * @param	mat2Addr: Address of the 3x1 operand
 * @param	resultAddr: Address of the 3x1 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_multiply_3x3_3x1(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Multiply two 3x3 matrices (address-based variant)
 * @param	mat1Addr: Address of the first 3x3 operand
 * @param	mat2Addr: Address of the second 3x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_multiply_3x3_address(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Multiply a 1x3 vector by a 3x3 matrix
 * @param	mat1Addr: Address of the 1x3 operand
 * @param	mat2Addr: Address of the 3x3 operand
 * @param	resultAddr: Address of the 1x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_multiply_1x3_3x3(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Multiply a 1x3 vector by a 3x1 vector (dot product)
 * @param	mat1Addr: Address of the 1x3 operand
 * @param	mat2Addr: Address of the 3x1 operand
 * @param	resultAddr: Address of the 1x1 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_multiply_1x3_3x1(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Multiply a 3x1 vector by a 1x3 vector (outer product)
 * @param	mat1Addr: Address of the 3x1 operand
 * @param	mat2Addr: Address of the 1x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_multiply_3x1_1x3(uintptr_t mat1Addr, uintptr_t mat2Addr, uintptr_t resultAddr);

/**
 * @brief	Transpose a 3x3 matrix
 * @param	matAddr: Address of the 3x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_transpose_3x3(uintptr_t matAddr, uintptr_t resultAddr);

/**
 * @brief	Transpose a 1x3 vector into a 3x1 vector
 * @param	matAddr: Address of the 1x3 operand
 * @param	resultAddr: Address of the 3x1 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_transpose_1x3(uintptr_t matAddr, uintptr_t resultAddr);

/**
 * @brief	Invert a 3x3 matrix
 * @param	matAddr: Address of the 3x3 operand
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_inverse_3x3(uintptr_t matAddr, uintptr_t resultAddr);

/**
 * @brief	Subtract a scalar from every element of a 3x3 matrix
 * @param	matAddr: Address of the 3x3 operand
 * @param	scalar: Scalar to subtract
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_scalar_subtract_3x3(uintptr_t matAddr, float_point_t scalar, uintptr_t resultAddr);

/**
 * @brief	Multiply every element of a 3x3 matrix by a scalar
 * @param	matAddr: Address of the 3x3 operand
 * @param	scalar: Scalar factor
 * @param	resultAddr: Address of the 3x3 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_scalar_multiply_3x3(uintptr_t matAddr, float_point_t scalar, uintptr_t resultAddr);

/**
 * @brief	Multiply every element of a 3x1 vector by a scalar
 * @param	matAddr: Address of the 3x1 operand
 * @param	scalar: Scalar factor
 * @param	resultAddr: Address of the 3x1 result
 * @retval	::matrix_status_t
 */
matrix_status_t MATRIX_scalar_multiply_3x1(uintptr_t matAddr, float_point_t scalar, uintptr_t resultAddr);

#ifdef __cplusplus
}
#endif

#endif /* OPERATIONS_MATRIX_MATRIX_V2_H_ */
