/*
 * Display_HW.h
 *
 *  Created on: 30 kwi 2026
 *      Author: Jakub Dziedzic
 */

#ifndef DISPLAY_HW_H
#define DISPLAY_HW_H

#include "stm32l476xx.h"
#include <stdint.h>

void Display_HW_Init(void);
void Display_time(uint32_t time_ms);
void Display_Distance(uint16_t distance);
void MAX7219_Clear(void);
void Display_zeros(void);

#endif
