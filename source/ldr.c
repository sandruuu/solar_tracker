/*
 * ldr.c
 *
 *  Created on: Dec 16, 2025
 *      Author: laura
 */


#include "ldr.h"
#include "fsl_clock.h"
#include "fsl_debug_console.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define ADC_BASE            ADC0
#define ADC_CHANNEL_GROUP   0U
#define ADC_IRQn            ADC0_IRQn

/*******************************************************************************
 * Channel mapping
 ******************************************************************************/
static const uint8_t s_adcChannels[ADC_LDR_COUNT] =
{
    0U,  // ADC0_SE0   (PTE20)
    4U,  // ADC0_SE4A  (PTE21)
    3U,  // ADC0_SE3   (PTE22)
    7U   // ADC0_SE7A  (PTE23)
};

/*******************************************************************************
 * Globals
 ******************************************************************************/
static volatile uint16_t g_adcValues[ADC_LDR_COUNT];
static volatile uint8_t g_currentChannel = 0U;
static volatile bool g_dataReady = false;

/*******************************************************************************
 * ISR
 ******************************************************************************/
void ADC0_IRQHandler(void)
{
    g_adcValues[g_currentChannel] =
        ADC16_GetChannelConversionValue(ADC_BASE, ADC_CHANNEL_GROUP);

    g_currentChannel++;

    if (g_currentChannel >= ADC_LDR_COUNT)
    {
        g_currentChannel = 0U;
        g_dataReady = true;
    }
    else
    {
		adc16_channel_config_t channelConfig = {0};
		channelConfig.channelNumber = s_adcChannels[g_currentChannel];
		channelConfig.enableInterruptOnConversionCompleted = true;

		ADC16_SetChannelConfig(ADC_BASE, ADC_CHANNEL_GROUP, &channelConfig);
    }
}

/*******************************************************************************
 * API
 ******************************************************************************/
void ADC_LDR_Init(void)
{
    adc16_config_t adcConfig;
//    adc16_channel_config_t channelConfig;

    ADC16_GetDefaultConfig(&adcConfig);
    adcConfig.referenceVoltageSource = kADC16_ReferenceVoltageSourceVref;
    adcConfig.resolution = kADC16_ResolutionSE16Bit;
    adcConfig.enableContinuousConversion = false;

    ADC16_Init(ADC_BASE, &adcConfig);

    if (ADC16_DoAutoCalibration(ADC_BASE) != kStatus_Success)
    {
        PRINTF("ADC calibration failed!\r\n");
    }

    EnableIRQ(ADC_IRQn);

//    channelConfig.channelNumber = s_adcChannels[0];
//    channelConfig.enableInterruptOnConversionCompleted = true;
//
//    ADC16_SetChannelConfig(ADC_BASE, ADC_CHANNEL_GROUP, &channelConfig);
}


void ADC_LDR_StartSequence(void)
{
    g_dataReady = false;
    g_currentChannel = 0;

    adc16_channel_config_t channelConfig = {0};
    channelConfig.channelNumber = s_adcChannels[0];
    channelConfig.enableInterruptOnConversionCompleted = true;

    // Asta declanșează prima întrerupere, care le va declanșa pe restul
    ADC16_SetChannelConfig(ADC_BASE, ADC_CHANNEL_GROUP, &channelConfig);
}

bool ADC_LDR_DataReady(void)
{
    return g_dataReady;
}

uint16_t ADC_LDR_GetValue(ldr_channel_t channel)
{
    return g_adcValues[channel];
}

float ADC_LDR_GetVoltage(ldr_channel_t channel)
{
    return (g_adcValues[channel] * 3.3f) / 65535.0f;
}
