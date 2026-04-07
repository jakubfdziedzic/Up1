#include "Display.h"
#include "MAX_7219.h"

static const uint8_t font[10][8] = {
    {0x1c, 0x22, 0x26, 0x2a, 0x32, 0x22, 0x1c, 0x00}, // 0
    {0x08, 0x18, 0x28, 0x08, 0x08, 0x08, 0x3e, 0x00}, // 1
    {0x1c, 0x22, 0x02, 0x04, 0x08, 0x10, 0x3e, 0x00}, // 2
    {0x3e, 0x04, 0x08, 0x04, 0x02, 0x22, 0x1c, 0x00}, // 3
    {0x04, 0x0c, 0x14, 0x24, 0x3e, 0x04, 0x04, 0x00}, // 4
    {0x3e, 0x20, 0x3c, 0x02, 0x02, 0x22, 0x1c, 0x00}, // 5
    {0x0c, 0x10, 0x20, 0x3c, 0x22, 0x22, 0x1c, 0x00}, // 6
    {0x3e, 0x02, 0x04, 0x08, 0x10, 0x10, 0x10, 0x00}, // 7
    {0x1c, 0x22, 0x22, 0x1c, 0x22, 0x22, 0x1c, 0x00}, // 8
    {0x1c, 0x22, 0x22, 0x1e, 0x02, 0x04, 0x18, 0x00}, // 9
};

static void Draw_Digit(uint8_t module_idx, uint8_t number, uint8_t add_dot) {
    if(number > 9) return;
    
    for(int row = 0; row < 8; row++) {
        uint8_t pattern = font[number][row];
        if (add_dot) {
            if (row == 2 || row == 4) {
                pattern |= 0x80; 
            }
        }
        MAX7219_Write(module_idx, row + 1, pattern); 
    }
}
void Display_time(void){
    // 1. Zabezpieczenie odczytu: czekamy na flagę RSF (Registers Synchronization Flag).
    // Gwarantuje to, że odczytamy poprawny, zaktualizowany czas, a nie "krzaki" 
    // podczas zmiany sekundy.
    RTC->ISR &= ~RTC_ISR_RSF;
    while ((RTC->ISR & RTC_ISR_RSF) == 0) { }

    // 2. Odczyt całego 32-bitowego rejestru czasu do jednej zmiennej
    uint32_t current_time = RTC->TR;

    // 3. Wyłuskanie gotowych cyfr z formatu BCD za pomocą masek bitowych
    uint8_t sec_ones = (current_time & 0x0000000F);          // Jednostki sekund (bity 0-3)
    uint8_t sec_tens = (current_time & 0x00000070) >> 4;     // Dziesiątki sekund (bity 4-6)
    uint8_t min_ones = (current_time & 0x00000F00) >> 8;     // Jednostki minut (bity 8-11)
    uint8_t min_tens = (current_time & 0x00007000) >> 12;    // Dziesiątki minut (bity 12-14)

    // 4. Wysłanie cyfr na odpowiednie matryce MAX7219
    Draw_Digit(3, min_tens, 0); // Moduł 3 (skrajny lewy) - bez kropki
    Draw_Digit(2, min_ones, 1); // Moduł 2 - z kropką jako separator (dwukropek)
    Draw_Digit(1, sec_tens, 0); // Moduł 1 - bez kropki
    Draw_Digit(0, sec_ones, 0); // Moduł 0 (skrajny prawy) - bez kropki}
}