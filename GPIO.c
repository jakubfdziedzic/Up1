#include "gpio.h"

void MX_GPIO_Init(void)
{
    // 1. WŁĄCZENIE ZEGARÓW DLA PORTÓW GPIO (Szyna AHB2)
    RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN);

    volatile uint32_t dummy = RCC->AHB2ENR;
    (void)dummy;

    // --- PORT A ---
    GPIOA->MODER &= ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE2 | GPIO_MODER_MODE3 | 
                      GPIO_MODER_MODE5 | GPIO_MODER_MODE7);

    // PA0: Wejście z Pull-up
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD0;  
    GPIOA->PUPDR |= GPIO_PUPDR_PUPD0_0; 

    // PA2, PA3: USART2 (AF7)
    GPIOA->MODER |= (GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1);
    GPIOA->OSPEEDR |= (GPIO_OSPEEDR_OSPEED2 | GPIO_OSPEEDR_OSPEED3); 
    GPIOA->AFR[0] &= ~((0xFU << (2 * 4)) | (0xFU << (3 * 4))); 
    GPIOA->AFR[0] |= ((7U << (2 * 4)) | (7U << (3 * 4)));      

    // PA5, PA7: SPI1 (AF5)
    GPIOA->MODER |= (GPIO_MODER_MODE5_1 | GPIO_MODER_MODE7_1);
    GPIOA->AFR[0] &= ~((0xFU << (5 * 4)) | (0xFU << (7 * 4))); 
    GPIOA->AFR[0] |= ((5U << (5 * 4)) | (5U << (7 * 4)));      

    // --- PORT B ---
    GPIOB->BSRR = GPIO_BSRR_BS5; 
    GPIOB->MODER &= ~GPIO_MODER_MODE5; 
    GPIOB->MODER |= GPIO_MODER_MODE5_0; 

    // --- PORT C ---
    GPIOC->MODER &= ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE8 | 
                      GPIO_MODER_MODE9 | GPIO_MODER_MODE13);

    GPIOC->MODER |= (GPIO_MODER_MODE6_0 | GPIO_MODER_MODE8_0);
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
}