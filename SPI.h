#ifndef SPI_H_
#define SPI_H_

#include "stm32l476xx.h"
#include <stdint.h>

void SPI1_Init(void);
void SPI_SendByte(uint8_t data);

#endif
