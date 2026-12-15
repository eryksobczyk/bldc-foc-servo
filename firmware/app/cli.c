#include "cli.h"
#include "FreeRTOS.h"
#include "log_uart.h"
#include "stm32g4xx_nucleo.h"
#include "task.h"
#include "uart_rx.h"
#include <stdbool.h>
#include <stdint.h>

#define CLI_TASK_STACK_WORDS 512U
#define CLI_TASK_PRIORITY (tskIDLE_PRIORITY + 1U)

static StackType_t cli_task_stack[CLI_TASK_STACK_WORDS];
static StaticTask_t cli_task_tcb;

extern UART_HandleTypeDef hlpuart1;

static void cli_task(void *params);

void cli_init(void)
{
    TaskHandle_t cli_task_handle =
        xTaskCreateStatic(cli_task, "cli", CLI_TASK_STACK_WORDS, NULL, CLI_TASK_PRIORITY,
                          cli_task_stack, &cli_task_tcb);
    configASSERT(cli_task_handle != NULL);
}

static void cli_task(void *params)
{
    (void)params;
    uart_rx_start(&hlpuart1);
    uint8_t byte = 0;
    for (;;) {
        if (uart_rx_get(&byte, portMAX_DELAY)) {
            log_write((const char *)&byte, sizeof byte);
        }
    }
}