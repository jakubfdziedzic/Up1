/*
 * Display_HW.c
 *
 *  Created on: 30 kwi 2026
 *      Author: Jakub Dziedzic
 */

#include "Display_HW.h"

#define MAX_DEVICES 4

//Prywatne makra dla MAX7219
#define REG_NO_OP           0x00
#define REG_DECODE_MODE     0x09
#define REG_INTENSITY       0x0A
#define REG_SCAN_LIMIT      0x0B
#define REG_SHUTDOWN        0x0C
#define REG_DISPLAY_TEST    0x0F

//Tablica znaków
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

// FUNKCJE SPRZĘTOWE (SPI & GPIO)
static inline void CS_Low(void)  { GPIOB->BSRR = GPIO_BSRR_BR5; }
static inline void CS_High(void) { GPIOB->BSRR = GPIO_BSRR_BS5; }

static void SPI_SendByte(uint8_t data){
    while(!(SPI1->SR & SPI_SR_TXE)); // Czekaj na wolny bufor
    *(volatile uint8_t *)&SPI1->DR = data;
}

static void MAX7219_Write(uint8_t device_index, uint8_t addr, uint8_t data) {
    if (device_index >= MAX_DEVICES) return;
    CS_Low();
    for(int i = MAX_DEVICES - 1; i >= 0; i--) {
        if(i == device_index) {
            SPI_SendByte(addr);
            SPI_SendByte(data);
        } else {
            SPI_SendByte(REG_NO_OP);
            SPI_SendByte(0x00);
        }
    }
    while (SPI1->SR & SPI_SR_BSY); // Blokada do końca transmisji
    CS_High();
}

static void MAX7219_WriteAll(uint8_t addr, uint8_t data) {
    CS_Low();
    for(int i = 0; i < MAX_DEVICES; i++) {
        SPI_SendByte(addr);
        SPI_SendByte(data);
    }
    while (SPI1->SR & SPI_SR_BSY);
    CS_High();
}

void MAX7219_Clear(void) {
    for(int i = 0; i < MAX_DEVICES; i++) {
        for(int row = 1; row <= 8; row++) {
            MAX7219_Write(i, row, 0x00);
        }
    }
}


void Display_HW_Init(void) {
    // 1. Zegary dla GPIOA, GPIOB oraz SPI1
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // 2. GPIO dla SPI (PA5 - SCK, PA7 - MOSI jako AF5)
    GPIOA->MODER &= ~(GPIO_MODER_MODE5 | GPIO_MODER_MODE7);
    GPIOA->MODER |= (GPIO_MODER_MODE5_1 | GPIO_MODER_MODE7_1);
    GPIOA->AFR[0] &= ~((0xFU << (5 * 4)) | (0xFU << (7 * 4)));
    GPIOA->AFR[0] |= ((5U << (5 * 4)) | (5U << (7 * 4)));
    GPIOA->OSPEEDR |= (GPIO_OSPEEDR_OSPEED5 | GPIO_OSPEEDR_OSPEED7);

    // 3. GPIO dla pinu CS (PB5 - Output)
    GPIOB->BSRR = GPIO_BSRR_BS5;
    GPIOB->MODER &= ~GPIO_MODER_MODE5;
    GPIOB->MODER |= GPIO_MODER_MODE5_0;

    // 4. Konfiguracja SPI1 (Master, f/16, Software Slave Mngmt)
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR_0 | SPI_CR1_BR_1 | SPI_CR1_SSI | SPI_CR1_SSM;
    SPI1->CR1 |= SPI_CR1_SPE;

    // 5. Inicjalizacja MAX7219
    MAX7219_WriteAll(REG_SHUTDOWN, 0x01);     // Wyjście z uśpienia
    MAX7219_WriteAll(REG_DISPLAY_TEST, 0x00); // Wyłącz test
    MAX7219_WriteAll(REG_DECODE_MODE, 0x00);  // Tryb matrycy LED
    MAX7219_WriteAll(REG_SCAN_LIMIT, 0x07);   // Skanuj wszystkie wiersze
    MAX7219_WriteAll(REG_INTENSITY, 0x07);    // Jasność (0x00-0x0F)

    MAX7219_Clear();
}

// FUNKCJE WYŚWIETLANIA (Logika aplikacji)
static void Draw_Digit(uint8_t module_idx, uint8_t number, uint8_t add_dot) {
    if(number > 9) return;
    for(int row = 0; row < 8; row++) {
        uint8_t pattern = font[number][row];
        if (add_dot && (row == 2 || row == 4)) pattern |= 0x80;
        MAX7219_Write(module_idx, row + 1, pattern);
    }
}

void Display_time(uint32_t time_ms) {
    uint32_t total_seconds = time_ms / 1000;
    uint8_t minutes = (total_seconds / 60) % 10;
    uint8_t seconds = total_seconds % 60;
    uint8_t tenths  = (time_ms % 1000) / 100;

    Draw_Digit(3, minutes,  0);
    Draw_Digit(2, seconds / 10, 1);
    Draw_Digit(1, seconds % 10, 0);
    Draw_Digit(0, tenths,   1);
}

//Funkcja do wywyołania dla testu czujnika
void Display_Distance(uint16_t distance) {
    Draw_Digit(3, (distance / 1000) % 10, 0);
    Draw_Digit(2, (distance / 100) % 10, 0);
    Draw_Digit(1, (distance / 10) % 10, 0);
    Draw_Digit(0, distance % 10, 0);
}

void Display_zeros(){
    Draw_Digit(3, 0, 0);
    Draw_Digit(2, 0, 0);
    Draw_Digit(1, 0, 0);
    Draw_Digit(0, 0, 0);
}
