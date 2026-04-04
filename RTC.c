#include "RTC.h"

void RTC_init(void){
  
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN; // Włączenie zegara kontrolera zasilania
    PWR->CR1 |=  PWR_CR1_DBP;            // Odblokowanie dostępu do domeny backup
    RCC->BDCR |= RCC_BDCR_LSEON;         // Włączenie zewnętrznego kwarcu

    while ((RCC->BDCR & RCC_BDCR_LSERDY) == 0) { } // Oczekiwanie na stabilizację kwarcu 

    RCC->BDCR |= RCC_BDCR_RTCSEL_0;       // Wybór kwarcu jako źródła taktowania
    RCC->BDCR |= RCC_BDCR_RTCEN;          // Włączenie peryferium RTC

    // Wpisanie sekwencji odblokowującej do rejestru WPR
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;

    RTC->ISR |= RTC_ISR_INIT;             // bit żądania ustawiony w tryb init

    while ((RTC->ISR & RTC_ISR_INITF) == 0) { } // oczekiwanie na potwierdzenie gotowości do kofiguracji

    //ustawienie preskalerów
    RTC->PRER = (127 << 16) | 255;

    RTC->ISR &= ~RTC_ISR_INIT;            //wyzerowanie bitu init czyli informacja o tym, że zegra ruszył

    //blokada rejestrów RTC
    RTC->WPR = 0xFF;
}

void RTC_reset_time(void){

   // Wpisanie (znowu) sekwencji odblokowującej do rejestru WPR reszta tak samo
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;

    RTC->ISR |= RTC_ISR_INIT;

    while ((RTC->ISR & RTC_ISR_INITF) == 0) { }

    RTC->TR = 0;                        // zerowanie rejestru w którym jest przechowywany czas

    RTC->ISR &= ~RTC_ISR_INIT;           

    RTC->WPR = 0xFF;
}
