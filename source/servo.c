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
