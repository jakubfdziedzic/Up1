#include "exti.h"

void MX_EXTI_Init(void)
{
    // 1. Włączenie zegara dla bloku SYSCFG
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    volatile uint32_t dummy = RCC->APB2ENR; 
    (void)dummy;

    // 2. Mapowanie pinu PC13 do linii EXTI13
    SYSCFG->EXTICR[3] &= ~SYSCFG_EXTICR4_EXTI13_Msk; 
    SYSCFG->EXTICR[3] |= (2U << SYSCFG_EXTICR4_EXTI13_Pos); 

    // 3. Konfiguracja bloku EXTI
    EXTI->IMR1 |= EXTI_IMR1_IM13;     
    EXTI->FTSR1 |= EXTI_FTSR1_FT13;   
    EXTI->RTSR1 &= ~EXTI_RTSR1_RT13;  

    // 4. Konfiguracja rdzenia ARM (NVIC)
    NVIC_SetPriorityGrouping(3U); 
    NVIC_SetPriority(EXTI15_10_IRQn, 0); 
    NVIC_EnableIRQ(EXTI15_10_IRQn);      
}