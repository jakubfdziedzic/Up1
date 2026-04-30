/*
 * Stopwatch_HW.h
 *
 *  Created on: 30 kwi 2026
 *      Author: Jakub Dziedzic
 */

#ifndef STOPWATCH_HW_H
#define STOPWATCH_HW_H

#include "stm32l476xx.h"
#include <stdint.h>
#include <stdbool.h>

// Flagi i dane eksportowane z przerwań
extern volatile uint16_t current_distance;
extern volatile bool measurement_ready;
extern volatile bool reset_requested; // Flaga od przycisku PC13

// Funkcje inicjalizujące i sterujące stoperem
void Stopwatch_HW_Init(void);
void TIM2_Start(void);
void TIM2_Stop(void);
void TIM2_Reset(void);
uint32_t TIM2_GetTime(void);

void Set_LED(bool state);

#endif
