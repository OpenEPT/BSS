/*
 * coulomb_counter.h
 *
 * Coulomb counter (CC): SoC from the integrated battery current.
 *
 *     SoC[k] = SoC[k-1] - I[k] * Ts / (Q_mAh * 3.6)
 *
 * I > 0 is discharge [A], Ts is the time since the previous step [s]
 * (the simulator passes algoPeriod * 10 ms), Q_mAh the capacity [mAh].
 * SoC is a fraction (1.0 = 100 %) and is not clamped to [0, 1].
 */

#ifndef COULOMB_COUNTER_COULOMB_COUNTER_H_
#define COULOMB_COUNTER_COULOMB_COUNTER_H_

#ifdef __cplusplus
extern "C" {
#endif

/* The accumulators are double on purpose: one 10 ms step changes SoC by about
 * 1e-7, which is below float resolution near 1.0 (6e-8), so a float SoC would
 * round away most of the steps. dSoC itself is computed in float. */
typedef struct {
    double soc;         /* state of charge [0..1] */
    double charge_mAh;  /* charge counted since Init, discharge positive [mAh] */
} CoulombCounter;

/* Reset the counter to soc_start (fraction, 1.0 = full). */
void   COULOMB_COUNTER_Init(CoulombCounter *cc, double soc_start);

/* One step: integrate current I_A [A] over Ts_s [s]. Returns the new SoC. */
double COULOMB_COUNTER_Step(CoulombCounter *cc, float I_A, float Ts_s, float capacity_mAh);

/* Current SoC without stepping. */
double COULOMB_COUNTER_GetSoc(const CoulombCounter *cc);

#ifdef __cplusplus
}
#endif

#endif /* COULOMB_COUNTER_COULOMB_COUNTER_H_ */
