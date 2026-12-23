#include "user_algos.h"

/* Descriptors of the user algorithms (defined in their own .c files) */
extern const openept_algo_desc_t USER_ALGO_EXAMPLE_CC;

/* Register a user algorithm by adding it here. The entries are listed after the
 * library algorithms, in this order. */
const openept_algo_desc_t *const USER_ALGOS[] = {
    &USER_ALGO_EXAMPLE_CC,
};

const unsigned USER_ALGO_COUNT = sizeof(USER_ALGOS) / sizeof(USER_ALGOS[0]);
