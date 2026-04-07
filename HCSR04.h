#ifndef HCSR04_H_
#define HCSR04_H_

#include "stm32l476xx.h"
#include <stdbool.h>

#define THRESHOLD 50 //cm
#define PRESCALER 3


void HCSR04_Init(void);
void HCSR04_Trigger(void);          // Funkcja tylko wysyła impuls (10us) i wraca
bool HCSR04_IsMovementDetected(void); // Funkcja do odczytu flagi
void HCSR04_ClearMovementFlag(void);    // Funkcja do kasowania flagi
bool HCSR04_IsDataReady(void); 		//Zwraca informację o tym, czy przerwanie zakończyło liczyć czas echa

#endif 
