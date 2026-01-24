/*
 * systick.c
 *
 *  Created on: Jan 23, 2026
 *      Author: sun_tracker
 *
 *  Implementare SysTick timer pentru citirea periodica a senzorilor LDR
 */

#include "systick.h"
#include "ldr.h"
#include "MKL25Z4.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* Clock-ul sistemului pentru KL25Z - 48MHz default */
#define CORE_CLOCK_HZ  48000000U

/*******************************************************************************
 * Globals
 ******************************************************************************/
static volatile uint32_t g_tickCount = 0U;
static volatile bool g_sampleReady = false;
static uint32_t g_sampleInterval = 0U;  /* in tick-uri (1 tick = 1ms) */

/*******************************************************************************
 * ISR
 ******************************************************************************/
void SysTick_Handler(void)
{
    g_tickCount++;
    
    /* Verificam daca a trecut intervalul de esantionare */
    if ((g_tickCount % g_sampleInterval) == 0U)
    {
        /* Declanseaza citirea ADC pentru toti senzorii */
        ADC_LDR_StartSequence();
        g_sampleReady = true;
    }
}

/*******************************************************************************
 * API
 ******************************************************************************/
void SysTick_Init(uint32_t sampleIntervalMs)
{
    /* Salvam intervalul de esantionare (in tick-uri = ms) */
    g_sampleInterval = sampleIntervalMs;
    
    /* Configuram SysTick pentru 1ms interrupt */
    /* SysTick_LOAD = (clock / 1000) - 1 pentru 1ms */
    uint32_t reloadValue = (CORE_CLOCK_HZ / 1000U) - 1U;
    
    /* Verificam sa nu depasim valoarea maxima de 24 biti */
    if (reloadValue > 0xFFFFFFU)
    {
        reloadValue = 0xFFFFFFU;
    }
    
    /* Configuram registrii SysTick */
    SysTick->LOAD = reloadValue;
    SysTick->VAL = 0U;  /* Curatam valoarea curenta */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |  /* Folosim clock-ul procesorului */
                    SysTick_CTRL_TICKINT_Msk |     /* Activam intreruperea */
                    SysTick_CTRL_ENABLE_Msk;       /* Pornim timer-ul */
    
    /* Prima citire dupa intervalul specificat */
    g_tickCount = 0U;
    g_sampleReady = false;
}

bool SysTick_SampleReady(void)
{
    return g_sampleReady;
}

void SysTick_ClearSampleFlag(void)
{
    g_sampleReady = false;
}

uint32_t SysTick_GetTicks(void)
{
    return g_tickCount;
}
