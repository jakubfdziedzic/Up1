#include "stm32l476xx.h"
#include "gpio.h"
#include "exti.h"
#include "RTC.h"
#include "Delay.h"
#include "SPI.h"
#include "MAX_7219.h"
#include "HCSR04.h"
#include "Display.h"
#include "Reset.h"

int main(void){

    // 1. Inicjalizacja peryferiów mikrokontrolera
    MX_GPIO_Init();
    MX_EXTI_Init();
    SPI1_Init();
    HCSR04_Init();
    RTC_init();

    MAX7219_Init();
    MAX7219_Clear();

    bool is_timing = false;

    while (1){

        Reset();

        // 2. Rozpoczęcie pomiaru odległości
        HCSR04_Trigger();

        // 3. Oczekiwanie na powrót dźwięku.
        // Dźwięk potrzebuje ok. 38 ms, aby pokonać drogę 2x 400cm (max zasięg czujnika).
        Delay(40);

        // 4. Sprawdzenie wyników pomiaru
        if(HCSR04_IsDataReady()){

            // Jeśli wykryto ruch i stoper jeszcze nie liczy
            if(HCSR04_IsMovementDetected() && !is_timing){

                RTC_reset_time();
                is_timing = true;
                HCSR04_ClearMovementFlag(); // Wyzerowanie flagi po użyciu
            }
        }

        // 5. Odświeżenie wyświetlacza (tylko jeśli czas ma być mierzony)
        if(is_timing){
            Display_time();
        }

        // 6. Odpoczynek dla czujnika (łącznie cykl potrwa ok. 60 ms, co zapobiega nakładaniu się echa)
        Delay(20);
    }
}

// --- Procedura Obsługi Przerwania (Interrupt Service Routine) ---
void EXTI15_10_IRQHandler(void){

    if (EXTI->PR1 & EXTI_PR1_PIF13){
        // 1. KASOWANIE FLAGI PRZERWANIA
        EXTI->PR1 |= EXTI_PR1_PIF13; 

        // 2. Zmiana stanu diody na PC8
        GPIOC->ODR ^= GPIO_ODR_OD8;
    }
}
