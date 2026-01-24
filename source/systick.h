/*
 * systick.h
 *
 *  Created on: Jan 23, 2026
 *      Author: sun_tracker
 *
 *  SysTick timer pentru citirea periodica a senzorilor LDR
 */

#ifndef SYSTICK_H_
#define SYSTICK_H_

#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* Intervalul de citire a senzorilor in milisecunde */
#define SYSTICK_SAMPLE_INTERVAL_MS  100U

/*******************************************************************************
 * API
 ******************************************************************************/
/**
 * @brief Initializeaza SysTick timer pentru esantionare periodica
 * @param sampleIntervalMs Intervalul de esantionare in milisecunde
 */
void SysTick_Init(uint32_t sampleIntervalMs);

/**
 * @brief Verifica daca a trecut intervalul de esantionare
 * @return true daca este timpul pentru o noua citire, false altfel
 */
bool SysTick_SampleReady(void);

/**
 * @brief Reseteaza flag-ul de esantionare (apelat dupa procesarea datelor)
 */
void SysTick_ClearSampleFlag(void);

/**
 * @brief Obtine numarul de tick-uri de la pornire
 * @return Numarul total de tick-uri
 */
uint32_t SysTick_GetTicks(void);

#endif /* SYSTICK_H_ */
