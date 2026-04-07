#include "Reset.h"

void Reset(void){

    //wykorzystanie pull-upa. Czyli jeśli pojawi się zero (wciśnięty przycisk) to dzieją się rzeczy
    if((GPIOA->IDR & GPIO_IDR_ID0) == 0){

        Delay(50); //deboucing

        if((GPIOA->IDR & GPIO_IDR_ID0) == 0){

            NVIC_SystemReset(); // To jest takie fajne makro wbudowane w pliki nagłówkowe rdzenia ARM
        }
    }
}