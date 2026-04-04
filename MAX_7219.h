#ifndef MAX_7219_H
#define MAX_7219_H

#include "stm32l476xx.h"

#define MAX_DEVICES 4

// Rejestry
#define REG_NO_OP           0x00
#define REG_DIGIT_0         0x01
#define REG_DIGIT_1         0x02
#define REG_DIGIT_2         0x03
#define REG_DIGIT_3         0x04
#define REG_DIGIT_4         0x05
#define REG_DIGIT_5         0x06
#define REG_DIGIT_6         0x07
#define REG_DIGIT_7         0x08
#define REG_DECODE_MODE     0x09
#define REG_INTENSITY       0x0A
#define REG_SCAN_LIMIT      0x0B
#define REG_SHUTDOWN        0x0C
#define REG_DISPLAY_TEST    0x0F

void MAX7219_Init(void);
void MAX7219_Write(uint8_t device_index, uint8_t addr, uint8_t data);
void MAX7219_Clear(void);
void MAX7219_WriteAll(uint8_t addr, uint8_t data);

#endif 