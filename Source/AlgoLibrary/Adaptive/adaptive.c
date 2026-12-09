/**
 * @file    adaptive.c
 * @brief   Adaptive Kalman filter implementation (Hybrid LP-driven)
 * @version 1.0.0
 * @date    05.03.2026
 * @author  Filip Radojevic & Haris Turkmanovic
 */

#include "adaptive.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/*******************************************************************************
 * Step API
 ******************************************************************************/

void KALMAN_ADAPTIVE_Init(AdaptiveEstimator *est, float_point_t soc_start)
{
    /* Start from all zeros. Fields that KALMAN_Init/KALMAN0_Init do not set
     * (e.g. Kalman0.r0, which only PARAMETERS_GetReistanceK0 writes on a region
     * change) must not hold garbage: in the simulator the estimator lives inside
     * a C++ object, not in zeroed static memory as in Run(). Garbage r0 gave NaN
     * right after the first K2 -> K0 switch. */
    memset(est, 0, sizeof(*est));

    float_point_t soc_var_k2_h = PARAMETERS_SocDeviationAndVariance(TARGET_SOC_VAR_K2_H);
    float_point_t soc_var_k0_h = PARAMETERS_SocDeviationAndVariance(TARGET_SOC_VAR_K0_H);

    KALMAN_Init(&est->k2);
    est->k2.x.data[0][0]  = soc_start;
    est->k2.x.data[1][0]  = 0.0f;
    est->k2.x.data[2][0]  = 0.0f;
    est->k2.Qk.data[0][0] = soc_var_k2_h;
    est->k2.Qk.data[1][1] = K2_Q_VF_H;
    est->k2.Qk.data[2][2] = K2_Q_VS_H;
    est->k2.Rk.data[0][0] = VOLTAGE_NOISE_VARIANCE;

    KALMAN0_Init(&est->k0);
    est->k0.x  = soc_start;
    est->k0.P  = 0.0f;
    est->k0.Qk = soc_var_k0_h;
    est->k0.Rk = VOLTAGE_NOISE_VARIANCE;

    LP_SetAll(&est->lp);

    est->selected_kalman = 2;
    est->kalman_changed  = 0u;
    est->res_duration    = 0.0f;
    est->soc             = soc_start;
    est->T2              = LP_MAX_SAMPLING_TIME;
    est->kep             = LP_MAX_SAMPLING_TIME;
    est->perf_k0         = 0;
    est->perf_k2         = 0;
}

AdaptiveStepResult KALMAN_ADAPTIVE_Step(AdaptiveEstimator *est, float_point_t I_A, float_point_t V)
{
    AdaptiveStepResult res = { ADAPTIVE_REGIME_LP, est->soc, est->T2, 0.0f };

    /* 1. Load Profiler */
    LoadProfilerResult lp_res = LP_Execute(&est->lp, I_A);
    est->T2  = lp_res.period;
    est->kep = lp_res.deltat;
    res.period = est->T2;

    /* 2. K0 -> K2 when current exceeds the threshold */
    if (I_A > K2_ENTRY_CURRENT_THR && est->selected_kalman == 1) {
        est->kalman_changed  = 1u;
        est->selected_kalman = 2;
        est->res_duration    = 0.0f;
    }

    if (!lp_res.updated)
        return res;

    /* 3. Re-init the Kalman we switched to, from the last estimate */
    if (est->kalman_changed) {
        if (est->selected_kalman == 1) {
            est->k0.x = est->soc;
            est->k0.P = 1e-13f;
        } else {
            est->k2.x.data[0][0] = est->soc;
            est->k2.x.data[1][0] = 0.0f;
            est->k2.x.data[2][0] = 0.0f;
            est->k2.P.data[0][0] = 1e-12f;
            est->k2.P.data[1][1] = 0.0f;
            est->k2.P.data[2][2] = 0.0f;
        }
        est->kalman_changed = 0u;
    }

    /* 4. Predict + update the selected Kalman with Ts = LP period */
    if (est->selected_kalman == 1) {
        KALMAN0_Predict(&est->k0, I_A, est->T2, BATTERY_CAPACITY_mAh, &est->perf_k0);
        est->soc     = KALMAN0_Update(&est->k0, I_A, V);
        res.regime   = ADAPTIVE_REGIME_LP_K0;
        res.residual = est->k0.residual;
    } else {
        KALMAN_Predict(&est->k2, I_A, est->T2, BATTERY_CAPACITY_mAh, &est->perf_k2);
        est->soc     = KALMAN_Update(&est->k2, I_A, V);
        res.regime   = ADAPTIVE_REGIME_LP_K2;
        res.residual = est->k2.residual;
    }
    res.soc = est->soc;

    /* 5. K2 -> K0 after RES_DURATION_LIMIT seconds of small residual */
    if (est->selected_kalman == 2) {
        if (fabs(est->k2.residual) <= RES_EXIT_THRESHOLD)
            est->res_duration += est->kep;
        else
            est->res_duration = 0.0f;

        if (est->res_duration >= RES_DURATION_LIMIT) {
            est->selected_kalman = 1;
            est->kalman_changed  = 1u;
            est->res_duration    = 0.0f;
        }
    }

    return res;
}

/*******************************************************************************
 * Offline run (PC reference): battery model + noise around the Step API
 ******************************************************************************/

static void KALMAN_ADAPTIVE_LoadNoise(int num_samples, float *noise_current, float *noise_voltage)
{
#if CHOOSE_PLATFORM == 1
    FILE *f = fopen("Input_Files/noise.csv", "r");
    if (!f) {
        printf("Nema noise.csv, koristim nule\n");
        memset(noise_current, 0, num_samples * sizeof(float));
        memset(noise_voltage, 0, num_samples * sizeof(float));
    } else {
        for (int i = 0; i < num_samples; i++)
            (void)fscanf(f, "%f,%f", &noise_current[i], &noise_voltage[i]);
        fclose(f);
    }
#else
    memset(noise_current, 0, num_samples * sizeof(float));
    memset(noise_voltage, 0, num_samples * sizeof(float));
#endif
}

static void KALMAN_ADAPTIVE_CalculateDoD(const KalmanSample *data, int num_samples,
                     float_point_t *DoD, float_point_t Q_C)
{
    float_point_t cumsum = 0.0f;
    for (int i = 0; i < num_samples; i++) {
        cumsum    += (float_point_t)data[i].current * BASE_SAMPLING_TIME;
        DoD[i]     = (SOC_START_SIGNAL / 100.0f) - (cumsum / Q_C * 3600.0f);
    }
}


int KALMAN_ADAPTIVE_Run(AdaptiveKalman *ctx)
{
    /* Check if profiler period is a multiple of base sampling time */
    if ((int)(LP_PROFILER_PERIOD * 1000) % (int)(BASE_SAMPLING_TIME * 1000) != 0) {
        printf("ERROR: Profiler period mora biti visekratnik BASE_SAMPLING_TIME!\n");
        return 1;
    }

    static float_point_t soc_true_list [ADAPTIVE_MAX_SAMPLES + 1];
    static float_point_t cc_list       [ADAPTIVE_MAX_SAMPLES + 1];
    static float_point_t DoD_calculated[ADAPTIVE_MAX_SAMPLES];
    static float         noise_current [ADAPTIVE_MAX_SAMPLES];
    static float         noise_voltage [ADAPTIVE_MAX_SAMPLES];
    static AdaptiveEstimator est;

    const float_point_t Q_C      = BATTERY_CAPACITY_mAh * 3.6f;
    const float_point_t E_INC_K2 = K2_ALGORITHM_DURATION_MS / 1000.0f * PLATFORM_CURRENT_MA / 3600.0f;
    const float_point_t E_INC_K0 = K0_ALGORITHM_DURATION_MS / 1000.0f * PLATFORM_CURRENT_MA / 3600.0f;
    const float_point_t E_INC_CC = CC_ALGORITHM_DURATION_MS / 1000.0f * PLATFORM_CURRENT_MA / 3600.0f;
    const int           N_profiler = (int)(LP_PROFILER_PERIOD / BASE_SAMPLING_TIME + 0.5f);

    KALMAN_ADAPTIVE_LoadNoise(ctx->num_samples, noise_current, noise_voltage);
    KALMAN_ADAPTIVE_CalculateDoD(ctx->data, ctx->num_samples, DoD_calculated, Q_C);
    KALMAN_ADAPTIVE_Init(&est, SOC_START_KALMAN / 100.0f);

    soc_true_list[0] = DoD_calculated[0];
    cc_list[0]       = DoD_calculated[0];

    /* Battery model state (the "real" battery, not the estimator) */
    float_point_t v_slow_term = 0.0f;
    float_point_t v_fast_term = 0.0f;
    float_point_t V_k_h       = 0.0f;   /* last voltage given to a Kalman */
    float_point_t energy_h    = 0.0f;
    float_point_t energy_cc   = 0.0f;

    for (int i = 0; i < ctx->num_samples; i++)
    {
        float_point_t I_k_term = (float_point_t)ctx->data[i].current + noise_current[i];
        float_point_t DoD      = soc_true_list[i];
        uint8_t       lp_runs  = (i % N_profiler == 0);
        AdaptiveStepResult r   = { ADAPTIVE_REGIME_LP, est.soc, est.T2, 0.0f };

        parameters_t p_term;
        PARAMETERS_GetReistanceCapacitanceAlways(DoD, &p_term);

        /* Platform is on while the algorithm runs */
        if (lp_runs && I_k_term * 1000.0f < PLATFORM_CURRENT_MA)
            I_k_term += PLATFORM_CURRENT_MA / 1000.0f;

        /* Terminal voltage of the battery model */
        float_point_t a_s = exp(-BASE_SAMPLING_TIME / (p_term.rs * p_term.cs));
        float_point_t a_f = exp(-BASE_SAMPLING_TIME / (p_term.rf * p_term.cf));
        v_slow_term = (v_slow_term - I_k_term * p_term.rs) * a_s + I_k_term * p_term.rs;
        v_fast_term = (v_fast_term - I_k_term * p_term.rf) * a_f + I_k_term * p_term.rf;

        if (lp_runs) {
            parameters_t p_h;
            int perf_ocv = 0;
            PARAMETERS_GetReistanceCapacitanceAlways(DoD, &p_h);
            float_point_t ocv_h = PARAMETERS_GetOCV(DoD, &perf_ocv);
            float_point_t V     = ocv_h - (I_k_term * p_h.r0 + v_slow_term + v_fast_term) + noise_voltage[i];

            r = KALMAN_ADAPTIVE_Step(&est, I_k_term, V);

            energy_h  += E_INC_CC;
            energy_cc += E_INC_CC;

            if (r.regime != ADAPTIVE_REGIME_LP) {
                V_k_h     = V;
                energy_h += (r.regime == ADAPTIVE_REGIME_LP_K0) ? E_INC_K0 : E_INC_K2;
#if CHOOSE_PLATFORM == 1
                fprintf(ctx->files.lp,
                    "Step %d: I=%.4fA SoC_true=%.4f%% SoC_H=%.4f%% err=%.4f%% "
                    "T2=%.2fs Kalman=%s res=%.4f E_H=%.6f\n",
                    i,
                    (double)I_k_term,
                    (double)(soc_true_list[i] * 100.0f),
                    (double)(r.soc * 100.0f),
                    (double)((r.soc - soc_true_list[i]) * 100.0f),
                    (double)r.period,
                    r.regime == ADAPTIVE_REGIME_LP_K0 ? "K0" : "K2",
                    (double)r.residual,
                    (double)energy_h);
#endif
            }
        }

        /* SoC progression: true and coulomb counting at Kalman runs */
        float_point_t delta_soc = (r.regime != ADAPTIVE_REGIME_LP) ? (I_k_term * r.period / Q_C) : 0.0f;
        soc_true_list[i+1]      = soc_true_list[i] - (BASE_SAMPLING_TIME * I_k_term) / Q_C;
        cc_list[i+1]            = cc_list[i] - delta_soc;

#if CHOOSE_PLATFORM == 1
        fprintf(ctx->files.results,
            "%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f\n",
            i,
            (double)soc_true_list[i+1],
            (double)cc_list[i+1],
            (double)est.soc,
            (double)V_k_h,
            (double)I_k_term,
            (double)(est.selected_kalman == 1 ? est.k0.residual : est.k2.residual));
#endif
    }

    /* Keep the caller's Kalman objects in sync with the final state */
    if (ctx->k2_h) *ctx->k2_h = est.k2;
    if (ctx->k0_h) *ctx->k0_h = est.k0;
    (void)energy_cc;

#if CHOOSE_PLATFORM == 1
    fclose(ctx->files.lp);
    fclose(ctx->files.results);
#endif
    printf("Adaptive gotovo.\n");
    return 0;
}
