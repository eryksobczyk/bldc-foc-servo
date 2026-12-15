#include "uart_rx.h"
#include "FreeRTOS.h"
#include "ring_buffer.h"
#include "task.h"
#include <stddef.h>
#include <stdint.h>

static TaskHandle_t uart_rx_task_handle;
static UART_HandleTypeDef *uart_rx = NULL;
static uint8_t storage[128];
static ring_buffer_t rb;
static uint8_t rx_byte;
static volatile uint32_t dropped_bytes;
static volatile uint32_t uart_error_cnt;

void uart_rx_start(UART_HandleTypeDef *huart)
{
    uart_rx = huart;
    uart_rx_task_handle = xTaskGetCurrentTaskHandle();
    rb_init(&rb, storage, sizeof storage);
    HAL_StatusTypeDef uart_receive = HAL_UART_Receive_IT(huart, &rx_byte, sizeof rx_byte);
    configASSERT(uart_receive == HAL_OK);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == uart_rx) {
        if (!rb_put(&rb, rx_byte)) {
            dropped_bytes++;
        }
        HAL_StatusTypeDef uart_receive = HAL_UART_Receive_IT(huart, &rx_byte, sizeof rx_byte);
        configASSERT(uart_receive == HAL_OK);
        BaseType_t ans = pdFALSE;
        vTaskNotifyGiveFromISR(uart_rx_task_handle, &ans);
        portYIELD_FROM_ISR(ans);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == uart_rx) {
        if (huart->ErrorCode &
            (HAL_UART_ERROR_PE | HAL_UART_ERROR_NE | HAL_UART_ERROR_FE | HAL_UART_ERROR_ORE)) {
            uart_error_cnt++;
        }
        if (huart->RxState == HAL_UART_STATE_READY) {
            HAL_StatusTypeDef uart_receive = HAL_UART_Receive_IT(huart, &rx_byte, sizeof rx_byte);
            configASSERT(uart_receive == HAL_OK);
        }
    }
}

bool uart_rx_get(uint8_t *byte, TickType_t timeout)
{
    for (;;) {
        if (rb_get(&rb, byte)) {
            return true;
        }
        if (ulTaskNotifyTake(pdTRUE, timeout) == 0) {
            return false;
        }
    }
}

uint32_t uart_rx_dropped_count(void) { return dropped_bytes; }
uint32_t uart_rx_error_count(void) { return uart_error_cnt; }