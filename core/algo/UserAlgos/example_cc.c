/*******************************************************************************
 * Example user algorithm: plain Coulomb counter.
 *
 * Shows everything a user algorithm needs: a private state, the five functions
 * of openept_algo_desc_t and the descriptor registered in user_algos.c.
 ******************************************************************************/
#include <stdlib.h>
#include "openept_algo.h"

typedef struct {
    double capacity_As;   /* [A*s] */
    double soc;           /* [0..1] */
} example_cc_t;

static void *create(const openept_algo_params_t *params, double soc_start)
{
    example_cc_t *s = (example_cc_t *)calloc(1, sizeof(*s));
    if (!s) return NULL;
    const double capacity_mAh = (params && params->capacity_mAh > 0.0) ? params->capacity_mAh : 457.0;
    s->capacity_As = capacity_mAh * 3.6;
    s->soc         = soc_start;
    return s;
}

static void reset(void *state, double soc_start)
{
    ((example_cc_t *)state)->soc = soc_start;
}

static void step(void *state, const openept_algo_input_t *in, openept_algo_output_t *out)
{
    example_cc_t *s = (example_cc_t *)state;
    s->soc -= in->current_A * in->dt_s / s->capacity_As;
    out->soc          = s->soc;
    out->soh          = 0.0;
    out->level        = 0;
    out->exec_time_us = 10;      /* estimated execution time on the MCU */
}

static const char *levelName(uint8_t level)
{
    return level == 0 ? "USER_CC" : NULL;
}

static void destroy(void *state)
{
    free(state);
}

const openept_algo_desc_t USER_ALGO_EXAMPLE_CC = {
    "User CC (example)", create, reset, step, levelName, destroy
};
