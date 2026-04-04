#define STM32L476xx

#include "stm32l476xx.h"
#include "gpio.h"
#include "exti.h"
#include "RTC.h"
#include "Delay.h"

int main(void)
{
    MX_GPIO_Init();
    MX_EXTI_Init();
    HCSR04_Init();
    RTC_init();

    while (1)
    {
        
    }
}

// --- Procedura Obsługi Przerwania (Interrupt Service Routine) ---
// Zostawiamy ją w main.c, ponieważ tutaj znajduje się "logika biznesowa" 
// (czyli decyzja o tym, że to akurat dioda na PC8 ma zmienić stan).
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR1 & EXTI_PR1_PIF13)
    {
        // 1. KASOWANIE FLAGI PRZERWANIA
        EXTI->PR1 |= EXTI_PR1_PIF13; 

        // 2. Zmiana stanu diody
        GPIOC->ODR ^= GPIO_ODR_OD8;
    }
}