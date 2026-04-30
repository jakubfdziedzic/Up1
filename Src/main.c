#include "stm32l476xx.h"
#include "Stopwatch_HW.h" // Inicjalizuje Timery, Czujnik (HC-SR04), Przycisk, Diodę LED
#include "Display_HW.h"   // Inicjalizuje SPI, piny MAX7219 i steruje matrycą LED
#include <stdbool.h>

// Definicja stanów maszyny stopera
typedef enum {
    State_Waiting,  // Oczekuje na pierwszy ruch (wyświetla dystans)
    State_Debounce, // Stoper ruszył, obiekt nadal przebywa pod czujnikiem
    State_Timing,   // Stoper biegnie w tle, czujnik wolny, ekran wyświetla czas
    State_Done      // Zmierzono okrążenie (drugi ruch), czas zatrzymany
} StopwatchState;

// Zmienna globalna dla maszyny stanów
StopwatchState state = State_Waiting;

// Próg detekcji (w centymetrach)
const uint16_t TRIGGER_DIST = 25;

int main(void) {
    // 1. GŁÓWNA INICJALIZACJA SYSTEMU
    Stopwatch_HW_Init();
    Display_HW_Init();

    uint8_t blink_counter = 0;
    bool show_display = true;

    while (1) {
        // ==========================================
        // 1. ZDARZENIE: Przycisk Reset (Asynchronicznie)
        // ==========================================
        if (reset_requested) {
            reset_requested = false; // Kasujemy flagę sprzętową z przerwania

            state = State_Waiting;
            TIM2_Stop();
            TIM2_Reset();
            MAX7219_Clear();
        }

        // ==========================================
        // 2. ZDARZENIE: Nowy pomiar dystansu (Co 100 ms)
        // ==========================================
         if (measurement_ready) {
            measurement_ready = false; // Kasujemy flagę sprzętową z przerwania

            uint16_t dist = current_distance;

            // --- Logika diody LED (dla ułatwienia kalibracji) ---
            if (dist > 0 && dist < TRIGGER_DIST) {
                Set_LED(true);  // Włącz diodę (funkcja zdefiniowana niżej)
            } else {
                Set_LED(false); // Wyłącz diodę
            }

            if (state == State_Waiting) {
                  Display_zeros();

                  } else if (state == State_Done) {
                       blink_counter++;
                       if (blink_counter >= 5) { // 5 cykli * 100ms = 500 ms
                           blink_counter = 0;
                           show_display = !show_display;
                       }

                   if (show_display) {
                       Display_time(TIM2_GetTime()); // Pokaż czas
                       } else {
                         MAX7219_Clear();
                       }

                    } else {
                        Display_time(TIM2_GetTime());
            }

            // Maszyna stanów
            switch(state) {
                case State_Waiting:
                    // Jeśli dystans jest poprawny (różny od 0 i mniejszy niż próg)
                    if (dist > 0 && dist < TRIGGER_DIST) {
                        TIM2_Reset();
                        TIM2_Start();
                        state = State_Debounce;
                    }
                    break;

                case State_Debounce:
                    // Czekamy aż obiekt odsunie się od czujnika
                    if (dist >= TRIGGER_DIST) {
                        state = State_Timing;
                    }
                    break;

                case State_Timing:
                    // Stoper leci, ponowne pojawienie się obiektu zamyka okrążenie
                    if (dist > 0 && dist < TRIGGER_DIST) {
                        TIM2_Stop();
                        state = State_Done;
                    }
                    break;

                case State_Done:
                    break;
            }
        }

         //tryb niskiego poziomu energii
        __WFI();
    }
}
