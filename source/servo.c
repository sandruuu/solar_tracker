/*
 * servo.c
 *
 *  Created on: Dec 16, 2025
 *      Author: balaura
 */

#include "servo.h"
#include "fsl_clock.h"

/*******************************************************************************
 * Local Definitions
 ******************************************************************************/
#define TPM_PRESCALE        kTPM_Prescale_Divide_16

/*******************************************************************************
 * Functions
 ******************************************************************************/

/**
 * @brief Initializeaza un singur canal PWM (reseteaza TPM-ul!)
 * NOTA: Nu folosi pentru mai multe canale pe acelasi TPM!
 */
void TPM_PWM_Init(TPM_Type *base,
                  tpm_chnl_t channel,
                  uint32_t pwmFreqHz,
                  uint8_t dutyCyclePercent)
{
    tpm_config_t tpmConfig;
    tpm_chnl_pwm_signal_param_t pwmParam;

    TPM_GetDefaultConfig(&tpmConfig);
    tpmConfig.prescale = TPM_PRESCALE;

    pwmParam.chnlNumber = channel;
    pwmParam.level = kTPM_HighTrue;
    pwmParam.dutyCyclePercent = dutyCyclePercent;

    TPM_Init(base, &tpmConfig);

    TPM_SetupPwm(base,
                 &pwmParam,
                 1U,
                 kTPM_CenterAlignedPwm,
                 pwmFreqHz,
                 CLOCK_GetFreq(kCLOCK_PllFllSelClk));

    TPM_StartTimer(base, kTPM_SystemClock);
}

/**
 * @brief Initializeaza doua canale PWM pe acelasi TPM (pentru 2 servo-uri)
 * @param base TPM base (ex: TPM2)
 * @param channel1 Primul canal (ex: azimut)
 * @param duty1 Duty cycle initial pentru primul canal
 * @param channel2 Al doilea canal (ex: elevatie)
 * @param duty2 Duty cycle initial pentru al doilea canal
 * @param pwmFreqHz Frecventa PWM (50Hz pentru servo SG90)
 */
void TPM_PWM_InitDual(TPM_Type *base,
                      tpm_chnl_t channel1, uint8_t duty1,
                      tpm_chnl_t channel2, uint8_t duty2,
                      uint32_t pwmFreqHz)
{
    tpm_config_t tpmConfig;
    tpm_chnl_pwm_signal_param_t pwmParams[2];

    /* Configurare TPM */
    TPM_GetDefaultConfig(&tpmConfig);
    tpmConfig.prescale = TPM_PRESCALE;

    /* Configurare canal 1 (azimut) */
    pwmParams[0].chnlNumber = channel1;
    pwmParams[0].level = kTPM_HighTrue;
    pwmParams[0].dutyCyclePercent = duty1;

    /* Configurare canal 2 (elevatie) */
    pwmParams[1].chnlNumber = channel2;
    pwmParams[1].level = kTPM_HighTrue;
    pwmParams[1].dutyCyclePercent = duty2;

    /* Initializare TPM o singura data */
    TPM_Init(base, &tpmConfig);

    /* Setup PWM pentru AMBELE canale simultan */
    TPM_SetupPwm(base,
                 pwmParams,
                 2U,  /* numarul de canale */
                 kTPM_CenterAlignedPwm,
                 pwmFreqHz,
                 CLOCK_GetFreq(kCLOCK_PllFllSelClk));

    /* Pornire timer */
    TPM_StartTimer(base, kTPM_SystemClock);
}

void TPM_PWM_UpdateDuty(TPM_Type *base,
                        tpm_chnl_t channel,
                        uint8_t dutyCyclePercent)
{
    TPM_UpdateChnlEdgeLevelSelect(base, channel, 0U);

    TPM_UpdatePwmDutycycle(base,
                           channel,
                           kTPM_CenterAlignedPwm,
                           dutyCyclePercent);

    TPM_UpdateChnlEdgeLevelSelect(base, channel, kTPM_HighTrue);
}
