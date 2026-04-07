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
    RTC->ISR &= ~RTC_ISR_RSF;
    while ((RTC->ISR & RTC_ISR_RSF) == 0) { }

    // 2. ODCZYT REJESTRÓW RTC (Kolejność jest krytyczna wg noty katalogowej STM32!)
    uint32_t current_ssr = RTC->SSR;  // Ułamki sekundy
    uint32_t current_time = RTC->TR;  // Czas (godziny, minuty, sekundy)
    volatile uint32_t dummy = RTC->DR;// PUSTY ODCZYT DATY - ODBLOKOWUJE REJESTRY CIENIA!
    (void)dummy; // Tłumi ostrzeżenie kompilatora o nieużywanej zmiennej

    // 3. Wyłuskanie gotowych cyfr z formatu BCD dla minut i sekund
    uint8_t min_ones = (current_time & 0x00000F00) >> 8;     // Jednostki minut (bity 8-11)
    uint8_t sec_tens = (current_time & 0x00000070) >> 4;     // Dziesiątki sekund (bity 4-6)
    uint8_t sec_ones = (current_time & 0x0000000F);          // Jednostki sekund (bity 0-3)

    // 4. Obliczenie dziesiątych części sekundy
    uint8_t tenths = ((255 - current_ssr) * 10) / 256;

    // 5. Wysłanie cyfr na odpowiednie matryce MAX7219
    	Draw_Digit(3, min_ones, 0); // 1. matryca - brak kropki (0)
        Draw_Digit(2, sec_tens, 1); // 2. matryca - włącz kropkę (1)
        Draw_Digit(1, sec_ones, 0); // 3. matryca - brak kropki (0)
        Draw_Digit(0, tenths, 1);   // 4. matryca - włącz kropkę (1)
}
