#include "cli.h"
#include "FreeRTOS.h"
#include "task.h"
#include "uart_log.h"
#include "uart_rx.h"
#include <stdbool.h>
#include <stdint.h>

#define CLI_TASK_STACK_WORDS 512U
#define CLI_TASK_PRIORITY (tskIDLE_PRIORITY + 1U)

static StackType_t cli_task_stack[CLI_TASK_STACK_WORDS];
static StaticTask_t cli_task_tcb;
static UART_HandleTypeDef *cli_huart;

static void cli_task(void *params);

void cli_init(UART_HandleTypeDef *huart)
{
    cli_huart = huart;
    TaskHandle_t cli_task_handle =
        xTaskCreateStatic(cli_task, "cli", CLI_TASK_STACK_WORDS, NULL, CLI_TASK_PRIORITY,
                          cli_task_stack, &cli_task_tcb);
    configASSERT(cli_task_handle != NULL);
}

static void cli_task(void *params)
{
    (void)params;
    uart_rx_start(cli_huart);
    uint8_t byte = 0;
    for (;;) {
        if (uart_rx_get(&byte, portMAX_DELAY)) {
            log_write((const char *)&byte, sizeof byte);
        }
    }
}