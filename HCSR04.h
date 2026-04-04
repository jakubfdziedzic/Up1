#ifndef HCSR04_H_
#define HCSR04_H_

#include "stm32l476xx.h"
#include <stdbool.h>

#define THRESHOLD 50 //cm
#define PRESCALER 15 


void HCSR04_Init(void);
void HCSR04_Trigger(void);          // Funkcja tylko wysyła impuls (10us) i wraca
bool HCSR04_IsMovementDetected(void); // Funkcja do odczytu flagi

#endif 