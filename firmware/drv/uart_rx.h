#ifndef UART_RX_H
#define UART_RX_H

#include "FreeRTOS.h"
#include "stm32g4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

// only in task
void uart_rx_start(UART_HandleTypeDef *huart);

// can be used only in task that used uart_rx_start
bool uart_rx_get(uint8_t *byte, TickType_t timeout);

uint32_t uart_rx_dropped_count(void);
uint32_t uart_rx_error_count(void);

#endif /* UART_RX_H*/