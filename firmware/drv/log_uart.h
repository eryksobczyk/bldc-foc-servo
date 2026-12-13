#ifndef LOG_UART_H
#define LOG_UART_H

#include "stm32g4xx_hal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void log_init(UART_HandleTypeDef *huart);

// task only, copies whole message or nothing, never blocks
bool log_write(const char *data, size_t len);

// task only, formats up to 127 chars (rest cut off), drops whole message if full, no %f
void log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

uint32_t log_dropped_count(void);

#endif /* LOG_UART_H */