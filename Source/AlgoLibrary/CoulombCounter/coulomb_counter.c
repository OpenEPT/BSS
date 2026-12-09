/*
 * coulomb_counter.c
 *
 * See coulomb_counter.h.
 */

#include <string.h>
#include "coulomb_counter.h"

#define CC_MAH_TO_AS 3.6f   /* 1 mAh = 3.6 As */

void COULOMB_COUNTER_Init(CoulombCounter *cc, double soc_start)
{
    memset(cc, 0, sizeof(*cc));
    cc->soc = soc_start;
}

double COULOMB_COUNTER_Step(CoulombCounter *cc, float I_A, float Ts_s, float capacity_mAh)
{
    const float dSoc = -(I_A * Ts_s) / (capacity_mAh * CC_MAH_TO_AS);

    cc->soc        += dSoc;
    cc->charge_mAh += (I_A * Ts_s) / CC_MAH_TO_AS;
    return cc->soc;
}

double COULOMB_COUNTER_GetSoc(const CoulombCounter *cc)
{
    return cc->soc;
}
