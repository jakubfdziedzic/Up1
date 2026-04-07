#include "SPI.h"

void SPI1_Init(void) {
    // 1. Włączenie zegara SPI1
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    volatile uint32_t dummy = RCC->APB2ENR;
    (void)dummy;

    // 2. Konfiguracja SPI1 (Master, preskaler f/16, Software Slave Management)
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR_0 | SPI_CR1_BR_1 | SPI_CR1_SSI | SPI_CR1_SSM;

    // 3. Uruchomienie układu SPI
    SPI1->CR1 |= SPI_CR1_SPE;
}

void SPI_SendByte(uint8_t data){
    // Czekaj aż bufor nadawczy będzie miał miejsce
    while(!(SPI1->SR & SPI_SR_TXE));

    // Wyślij bajt
    *(volatile uint8_t *)&SPI1->DR = data;
}
