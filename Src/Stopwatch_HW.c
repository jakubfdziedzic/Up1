/*
 * Stopwatch_HW.c
 *
 *  Created on: 30 kwi 2026
 *      Author: Jakub Dziedzic
 */

#include "Stopwatch_HW.h"

volatile uint16_t current_distance = 0;
volatile bool measurement_ready = false;
volatile bool reset_requested = false;

// ==========================================
// INICJALIZACJA SPRZĘTU
// ==========================================
void Stopwatch_HW_Init(void) {
    // 1. Zegary (AHB2 dla GPIO, APB1/APB2 dla Timerów i SYSCFG)
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN ;//| RCC_APB2ENR_TIM15EN
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN | RCC_APB1ENR1_TIM7EN | RCC_APB1ENR1_TIM2EN;

    // 2. GPIO (PC7-TRIG, PC9-ECHO, PC13-Przycisk)
    // PC7 (TRIG) - Wyjście
    GPIOC->MODER &= ~GPIO_MODER_MODE7_1;
    GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED7;
    GPIOC->BRR = GPIO_BRR_BR7;
    // PC9 (ECHO) - Wejście z Pull-Down
    GPIOC->MODER &= ~GPIO_MODER_MODE9;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD9;
    GPIOC->PUPDR |= GPIO_PUPDR_PUPD9_1;
    // PC13 (Przycisk) - Wejście
    GPIOC->MODER &= ~GPIO_MODER_MODE13;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
    // PC8 (Dioda LED) - Wyjście
    GPIOC->MODER &= ~GPIO_MODER_MODE8;
    GPIOC->MODER |= GPIO_MODER_MODE8_0;

    // 3. EXTI (Dla pinu 9 oraz 13)
    SYSCFG->EXTICR[2] &= ~SYSCFG_EXTICR3_EXTI9_Msk;
    SYSCFG->EXTICR[2] |= SYSCFG_EXTICR3_EXTI9_PC;
    SYSCFG->EXTICR[3] &= ~SYSCFG_EXTICR4_EXTI13_Msk;
    SYSCFG->EXTICR[3] |= SYSCFG_EXTICR4_EXTI13_PC;

    EXTI->IMR1 |= EXTI_IMR1_IM9 | EXTI_IMR1_IM13;
    EXTI->RTSR1 |= EXTI_RTSR1_RT9 | EXTI_RTSR1_RT13; // Narastające
    EXTI->FTSR1 |= EXTI_FTSR1_FT9;                   // Opadające (tylko Echo)

    NVIC_SetPriority(EXTI9_5_IRQn, 1);
    NVIC_EnableIRQ(EXTI9_5_IRQn);
    NVIC_SetPriority(EXTI15_10_IRQn, 1);
    NVIC_EnableIRQ(EXTI15_10_IRQn);

    // 4. TIMERY (TIM6=Echo, TIM15=Trig, TIM7=Interwał 100ms, TIM2=Stoper)
    TIM6->PSC = 3;
    TIM6->ARR = 0xFFFF;
    TIM6->EGR |= TIM_EGR_UG;

    TIM15->PSC = 3;
    TIM15->ARR = 10; //ewentualnie wydłużać dla testu
    TIM15->CR1 |= TIM_CR1_OPM;
    //TIM15->DIER |= TIM_DIER_UIE;
    //NVIC_SetPriority(TIM1_BRK_TIM15_IRQn, 2);
    //NVIC_EnableIRQ(TIM1_BRK_TIM15_IRQn);

    TIM7->PSC = 3999;
    TIM7->ARR = 99;
    TIM7->DIER |= TIM_DIER_UIE;
    NVIC_SetPriority(TIM7_IRQn, 3);
    NVIC_EnableIRQ(TIM7_IRQn);

    TIM2->PSC = 3999;
    TIM2->ARR = 0xFFFFFFFF;
    TIM2->EGR |= TIM_EGR_UG;

    // Start automatycznego próbkowania
    TIM7->CR1 |= TIM_CR1_CEN;
}

// FUNKCJE STOPERA (TIM2)
void TIM2_Start(void) { TIM2->CR1 |= TIM_CR1_CEN; }
void TIM2_Stop(void)  { TIM2->CR1 &= ~TIM_CR1_CEN; }
void TIM2_Reset(void) { TIM2->CNT = 0; }
uint32_t TIM2_GetTime(void) { return TIM2->CNT; }

//void TIM7_IRQHandler(void) {
//    if (TIM7->SR & TIM_SR_UIF) {
//        TIM7->SR &= ~TIM_SR_UIF; // Skasowanie flagi z TIM7
//
//        // 1. Stan wysoki na pin TRIG (PC7)
//        GPIOC->BSRR = GPIO_BSRR_BS7;
//
//        // 2. Zwykła pętla opóźniająca (zastępuje problematyczny TIM15)
//        for (volatile int i = 0; i < 30; i++) {
//            // Pusta pętla - procesor po prostu marnuje tu kilka mikrosekund
//        }
//
//        // 3. Stan niski na pin TRIG (PC7)
//        GPIOC->BSRR = GPIO_BSRR_BR7;
//    }
//}


void TIM7_IRQHandler(void) {
    if (TIM7->SR & TIM_SR_UIF) {
        TIM7->SR &= ~TIM_SR_UIF; // Skasowanie flagi

        // 1. Stan wysoki na pin TRIG (PC7)
        GPIOC->BSRR = GPIO_BSRR_BS7;

        // 2. Start licznika TIM15 i czekanie dokładnie 10 us
        TIM15->CNT = 0;
        TIM15->CR1 |= TIM_CR1_CEN;
        while(TIM15->CR1 & TIM_CR1_CEN); // Czekaj aż timer sam się wyłączy (One Pulse Mode)

        // 3. Stan niski na pin TRIG (PC7) - koniec impulsu wyzwalającego
        GPIOC->BSRR = GPIO_BSRR_BR7;
    }
}


//void TIM7_IRQHandler(void) {
//    if (TIM7->SR & TIM_SR_UIF) {
//        TIM7->SR &= ~TIM_SR_UIF;
//        GPIOC->BSRR = GPIO_BSRR_BS7;
//        TIM15->EGR |= TIM_EGR_UG;
//        TIM15->CR1 |= TIM_CR1_CEN;
//    }
//}

//void TIM1_BRK_TIM15_IRQHandler(void) {
//    if (TIM15->SR & TIM_SR_UIF) {
//        TIM15->SR &= ~TIM_SR_UIF;
//        GPIOC->BSRR = GPIO_BSRR_BR7;
//    }
//}

void EXTI9_5_IRQHandler(void) {
    if (EXTI->PR1 & EXTI_PR1_PIF9) {
        EXTI->PR1 = EXTI_PR1_PIF9;
        if (GPIOC->IDR & (1 << 9)) {
            TIM6->CR1 &= ~TIM_CR1_CEN;
            TIM6->CNT = 0;
            TIM6->CR1 |= TIM_CR1_CEN;
        } else {
            TIM6->CR1 &= ~TIM_CR1_CEN;
            current_distance = TIM6->CNT / 58;
            measurement_ready = true;
        }
    }
}

// Przerwanie od przycisku Reset (PC13)
void EXTI15_10_IRQHandler(void){
    if (EXTI->PR1 & EXTI_PR1_PIF13){
        EXTI->PR1 = EXTI_PR1_PIF13; // Kasowanie flagi
        reset_requested = true;
    }
}

// Funkcja pomocnicza do zapalania i gaszenia diody na pinie PC8
void Set_LED(bool state) {
    if (state) {
        GPIOC->ODR |= GPIO_ODR_OD8;  // Włącz diodę
    } else {
        GPIOC->ODR &= ~GPIO_ODR_OD8; // Wyłącz diodę
    }
}
