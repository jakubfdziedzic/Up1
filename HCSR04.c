#include "hcsr04.h"

// Zmienna globalna dla tego pliku (volatile, bo modyfikowana w przerwaniu)
volatile bool movement_detected = false;

void HCSR04_Init(void)
{
    // --- 1. Konfiguracja Timera 6 (Czasomierz) ---
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;
    volatile uint32_t dummy = RCC->APB1ENR1;
    (void)dummy;

    TIM6->PSC = PRESCALER; 
    TIM6->ARR = 0xFFFF;         

    // --- 2. Konfiguracja Przerwań dla PC9 (Echo) ---
    // Włączenie zegara dla SYSCFG
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    dummy = RCC->APB2ENR;
    (void)dummy;

    // Mapowanie pinu PC9 do linii EXTI9
    // Rejestr EXTICR[2] odpowiada za linie od 8 do 11.
    SYSCFG->EXTICR[2] &= ~SYSCFG_EXTICR3_EXTI9_Msk; 
    SYSCFG->EXTICR[2] |= (2U << SYSCFG_EXTICR3_EXTI9_Pos); // 2 to Port C

    // Odmaskowanie przerwania dla linii 9
    EXTI->IMR1 |= EXTI_IMR1_IM9;
    
    // USTAWIENIE OBU ZBOCZY (Narastające - początek pomiaru, Opadające - koniec pomiaru)
    EXTI->RTSR1 |= EXTI_RTSR1_RT9; // Rising Trigger
    EXTI->FTSR1 |= EXTI_FTSR1_FT9; // Falling Trigger

    // Włączenie przerwania EXTI9_5 w NVIC rdzenia ARM
    NVIC_SetPriority(EXTI9_5_IRQn, 1); // Priorytet niższy niż przycisk (który miał 0)
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void HCSR04_Trigger(void)
{
    // 1. Wysłanie impulsu wyzwalającego (Trig - PC6) na 10us
    GPIOC->BSRR = GPIO_BSRR_BS6; // HIGH
    
    // Krótkie opóźnienie na uruchomionym na chwilę timerze
    TIM6->CR1 |= TIM_CR1_CEN;
    TIM6->CNT = 0;
    while(TIM6->CNT < 10); 
    TIM6->CR1 &= ~TIM_CR1_CEN; // Zatrzymanie timera po 10us

    GPIOC->BSRR = GPIO_BSRR_BR6; // LOW
    
    // Po wykonaniu tej funkcji procesor jest wolny.
    // Czeka, aż sprzęt sam zgłosi przerwanie od pinu PC9.
}

bool HCSR04_IsMovementDetected(void)
{
    // Zwraca tylko aktualny stan zmiennej zaktualizowanej przez przerwanie
    return movement_detected;
}

// --- Procedura Obsługi Przerwania dla linii 5-9 ---
// Zostawiamy ją tutaj, aby plik main.c był czysty.
void EXTI9_5_IRQHandler(void)
{
    // Sprawdzamy, czy przerwanie wywołała linia 9 (pin Echo)
    if (EXTI->PR1 & EXTI_PR1_PIF9)
    {
        // 1. Skasowanie flagi przerwania (wpisanie 1)
        EXTI->PR1 |= EXTI_PR1_PIF9;

        // 2. Sprawdzenie, które to było zbocze (odczytujemy stan pinu PC9)
        if (GPIOC->IDR & GPIO_IDR_ID9) 
        {
            // STAN WYSOKI (Zbocze narastające) -> Echo wysłane, zaczynamy pomiar czasu
            TIM6->CNT = 0;             // Wyzeruj licznik
            TIM6->CR1 |= TIM_CR1_CEN;  // Włącz timer (zacznij liczyć mikrosekundy)
        }
        else 
        {
            // STAN NISKI (Zbocze opadające) -> Echo odebrane, zatrzymujemy timer i obliczamy odległość
            TIM6->CR1 &= ~TIM_CR1_CEN; // Zatrzymanie timera
            uint16_t time_us = TIM6->CNT; // Odczytanie czasu

            // Przeliczenie na centymetry i aktualizacja flagi
            uint16_t distance_cm = time_us / 58;
            
            if (distance_cm > 0 && distance_cm <= THRESHOLD) movement_detected = true;

            else movement_detected = false;

        }
    }
}