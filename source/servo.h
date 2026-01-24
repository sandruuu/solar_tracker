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

/* Initializare singur canal (reseteaza TPM!) */
void TPM_PWM_Init(TPM_Type *base,
                  tpm_chnl_t channel,
                  uint32_t pwmFreqHz,
                  uint8_t dutyCyclePercent);

/* Initializare dual-channel pe acelasi TPM (pentru 2 servo-uri) */
void TPM_PWM_InitDual(TPM_Type *base,
                      tpm_chnl_t channel1, uint8_t duty1,
                      tpm_chnl_t channel2, uint8_t duty2,
                      uint32_t pwmFreqHz);

/* Actualizare duty cycle */
void TPM_PWM_UpdateDuty(TPM_Type *base,
                        tpm_chnl_t channel,
                        uint8_t dutyCyclePercent);

#endif /* TPM_PWM_H_ */
