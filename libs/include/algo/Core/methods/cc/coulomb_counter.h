/**
 ******************************************************************************
 * @file	coulomb_counter.h
 *
 * @brief	Coulomb Counter (CC): state of charge from the integrated battery
 * 			current:
 *
 * 			    SoC[k] = SoC[k-1] - I[k] * Ts / (Q_mAh * 3.6)
 *
 * 			I > 0 is discharge [A], Ts is the time since the previous step [s],
 * 			Q_mAh the capacity [mAh]. SoC is a fraction (1.0 = 100%) and is not
 * 			clamped to [0, 1]. All public Coulomb Counter functions are declared
 * 			in this header file.
 *
 * @author	OpenEPT team
 * @email	www.openept.net
 * @date	December 2026
 ******************************************************************************
 */

#ifndef COULOMB_COUNTER_COULOMB_COUNTER_H_
#define COULOMB_COUNTER_COULOMB_COUNTER_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief	Coulomb Counter state
 *
 * 			The accumulators are double on purpose: one 10 ms step changes SoC
 * 			by about 1e-7, below float resolution near 1.0 (6e-8), so a float SoC
 * 			would round away most of the steps. dSoC itself is computed in float.
 */
typedef struct {
	double soc;			/*!< State of charge [0..1] */
	double charge_mAh;	/*!< Charge counted since Init, discharge positive [mAh] */
} coulomb_counter_t;

/**
 * @brief	Reset the counter to a starting state of charge
 * @param	cc: Coulomb Counter instance
 * @param	soc_start: Initial state of charge (fraction, 1.0 = full)
 * @retval	void
 */
void COULOMB_COUNTER_Init(coulomb_counter_t *cc, double soc_start);

/**
 * @brief	Integrate one step and return the new state of charge
 * @param	cc: Coulomb Counter instance
 * @param	I_A: Battery current [A], I > 0 = discharge
 * @param	Ts_s: Time since the previous step [s]
 * @param	capacity_mAh: Battery capacity [mAh]
 * @retval	New state of charge [0..1]
 */
double COULOMB_COUNTER_Step(coulomb_counter_t *cc, float I_A, float Ts_s, float capacity_mAh);

/**
 * @brief	Get the current state of charge without stepping
 * @param	cc: Coulomb Counter instance
 * @retval	State of charge [0..1]
 */
double COULOMB_COUNTER_GetSoc(const coulomb_counter_t *cc);

#ifdef __cplusplus
}
#endif

#endif /* COULOMB_COUNTER_COULOMB_COUNTER_H_ */
