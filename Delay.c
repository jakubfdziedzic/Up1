#include "Delay.h"

void Delay(uint32_t ms){

    //Ustawienie przeładowania na 1ms
    SysTick->LOAD = 4000 - 1;

    //Wyzerowanie licznika i flagi countflag
    SysTick->VAL = 0;

    //Włączenie licznika
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk; 

    //Pętla która robi opóźnienie
    for(uint32_t i = ms; i < 0; i++){
        //Tutaj jest czekane aż flaga countflag zostanie ustawiona, czyli kiedy licznik skończy liczyć
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0) { }
    }

    SysTick->CTRL = 0;
}
