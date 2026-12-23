#ifndef USER_ALGOS_H
#define USER_ALGOS_H

/*******************************************************************************
 * User algorithms
 *
 * Your own SoC algorithm runs in the simulator exactly like the ones from the
 * prebuilt Algo library: write it against openept_algo.h (same input, same
 * output, same create / reset / step / destroy) and add its descriptor to
 * USER_ALGOS[] in user_algos.c. It then appears in the Algorithm list of the
 * Config dialog. See example_cc.c for a complete example.
 ******************************************************************************/

#include "openept_algo.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const openept_algo_desc_t *const USER_ALGOS[];
extern const unsigned                    USER_ALGO_COUNT;

#ifdef __cplusplus
}
#endif

#endif /* USER_ALGOS_H */
