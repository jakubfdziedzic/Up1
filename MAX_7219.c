#include "MAX_7219.h"
#include "Delay.h"

//static oznacza, że funkcja ma zasięg tylko pliku, w którym się znajduje
//inline oznacza, ze funkcja ma się wykonać bezpośrednio w miejscu wywołania. Można to też zrobić makrem ale ja sobie wolałem to tak zrobić

static inline void CS_Low(void){
    GPIOB->BSRR = GPIO_BSRR_BR5; //Bit reset (stan niski)
}

static inline void CS_High(void){
    GPIOB->BSRR = GPIO_BSRR_BS5; //Bit reset (stan wysoki)
}

static void SPI_SendByte(uint8_t data){

    //czekaj aż bufor nadawaczy będzie miał miejsce
    while(!(SPI1->SR & SPI_SR_TXE))

    //wyślij bajt. Wskaźnik jest aby zapisać dokładnie 8 bitów do kolejki
    *(volatile uint8_t *)&SPI1->DR = data;
}

void MAX7219_Write(uint8_t device_index, uint8_t addr, uint8_t data) {
    if (device_index >= MAX_DEVICES) return;

    CS_Low(); // Opuść CS, aby rozpocząć komunikację
    
    for(int i = MAX_DEVICES - 1; i >= 0; i--) {
        if(i == device_index) {
            // Jeśli to docelowy wyświetlacz, wyślij adres i właściwe dane
            SPI_SendByte(addr);
            SPI_SendByte(data);
        } else {
            // Przepchnij "puste" dane (NO_OP) do pozostałych wyświetlaczy
            SPI_SendByte(REG_NO_OP);
            SPI_SendByte(0x00);
        }
    }
    //czekaj aż wypchną się ostatnie bity
    while (SPI1->SR & SPI_SR_BSY)   //Flaga BSY blokuje program do momentu, aż SCK zacznie działać
    
    CS_High(); // Podnieś CS, aby zatrzasnąć dane w układach MAX7219
}

void MAX7219_WriteAll(uint8_t addr, uint8_t data) {
    
    CS_Low();

    for(int i = 0; i < MAX_DEVICES; i++) {
        SPI_SendByte(addr);
        SPI_SendByte(data);
    }
    while (SPI1->SR & SPI_SR_BSY)

    CS_High();
}

void MAX7219_Clear(void) {
    for(int i = 0; i < MAX_DEVICES; i++) {
        for(int row = 1; row <= 8; row++) {
            MAX7219_Write(i, row, 0x00);
        }
    }
}

void MAX7219_Init(void) {
    // Obudź układy
    MAX7219_WriteAll(REG_SHUTDOWN, 0x01);
    MAX7219_WriteAll(REG_DISPLAY_TEST, 0x00);
    MAX7219_WriteAll(REG_DECODE_MODE, 0x00);
    MAX7219_WriteAll(REG_SCAN_LIMIT, 0x07);
    MAX7219_WriteAll(REG_INTENSITY, 0x02); // Mała jasność

    // TEST WYŚWIETLACZA 
    MAX7219_WriteAll(REG_DISPLAY_TEST, 0x01); 
    Delay(500);
    MAX7219_WriteAll(REG_DISPLAY_TEST, 0x00);

    MAX7219_Clear();
}