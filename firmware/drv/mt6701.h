#ifndef MT6701_H
#define MT6701_H

#include <stdbool.h>
#include <stdint.h>
#include <stm32g4xx_hal.h>

void mt6701_init(SPI_HandleTypeDef *hspi);
bool mt6701_read_raw(uint16_t words[2]);

#endif