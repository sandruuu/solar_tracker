#ifndef TPM_PWM_H_
#define TPM_PWM_H_

#include "fsl_tpm.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define TPM_PWM_DUTY_MIN    2U
#define TPM_PWM_DUTY_MAX    12U

/*******************************************************************************
 * API
 ******************************************************************************/
void TPM_PWM_Init(TPM_Type *base,
                  tpm_chnl_t channel,
                  uint32_t pwmFreqHz,
                  uint8_t dutyCyclePercent);

void TPM_PWM_UpdateDuty(TPM_Type *base,
                        tpm_chnl_t channel,
                        uint8_t dutyCyclePercent);

#endif /* TPM_PWM_H_ */
