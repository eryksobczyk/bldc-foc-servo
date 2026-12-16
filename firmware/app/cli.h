#ifndef CLI_H
#define CLI_H
#include "stm32g4xx_hal.h"
#include <stdbool.h>
#include <stddef.h>

void cli_init(UART_HandleTypeDef *huart);

typedef bool (*cli_handler_t)(size_t argc, char *argv[]);

typedef struct {
    const char *name;
    const char *help;
    cli_handler_t handler;
} cli_cmd_t;

#endif /* CLI_H */