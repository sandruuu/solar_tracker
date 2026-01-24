/*
 * ldr.h
 *
 *  Created on: Dec 16, 2025
 *      Author: laura
 */

#ifndef LDR_H_
#define LDR_H_


#include "fsl_adc16.h"
#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define ADC_LDR_COUNT 4U

typedef enum
{
    LDR_0 = 0,   // ADC0_SE0  - PTE20
    LDR_1,       // ADC0_SE4A - PTE21
    LDR_2,       // ADC0_SE3  - PTE22
    LDR_3        // ADC0_SE7A - PTE23
} ldr_channel_t;

/*******************************************************************************
 * API
 ******************************************************************************/
void ADC_LDR_Init(void);
void ADC_LDR_StartSequence(void);
bool ADC_LDR_DataReady(void);
uint16_t ADC_LDR_GetValue(ldr_channel_t channel);
float ADC_LDR_GetVoltage(ldr_channel_t channel);


#endif /* LDR_H_ */
