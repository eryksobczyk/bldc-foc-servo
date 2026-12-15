#include "uart_rx.h"
#include "FreeRTOS.h"
#include "ring_buffer.h"
#include "task.h"
#include <stddef.h>
#include <stdint.h>

#define UART_RX_BUFFER_SIZE 128U

static TaskHandle_t uart_rx_task_handle;
static UART_HandleTypeDef *rx_huart = NULL;
static uint8_t rx_storage[UART_RX_BUFFER_SIZE];
static ring_buffer_t rx_rb;
static uint8_t rx_byte;
static volatile uint32_t dropped_bytes;
static volatile uint32_t uart_error_cnt;

void uart_rx_start(UART_HandleTypeDef *huart)
{
    rx_huart = huart;
    uart_rx_task_handle = xTaskGetCurrentTaskHandle();
    rb_init(&rx_rb, rx_storage, sizeof rx_storage);
    HAL_StatusTypeDef uart_receive = HAL_UART_Receive_IT(huart, &rx_byte, sizeof rx_byte);
    configASSERT(uart_receive == HAL_OK);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == rx_huart) {
        if (!rb_put(&rx_rb, rx_byte)) {
            dropped_bytes++;
        }
        HAL_StatusTypeDef uart_receive = HAL_UART_Receive_IT(huart, &rx_byte, sizeof rx_byte);
        if (uart_receive != HAL_OK) {
            uart_error_cnt++;
        }
        BaseType_t higher_prio_woken = pdFALSE;
        vTaskNotifyGiveFromISR(uart_rx_task_handle, &higher_prio_woken);
        portYIELD_FROM_ISR(higher_prio_woken);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == rx_huart) {
        if (huart->ErrorCode &
            (HAL_UART_ERROR_PE | HAL_UART_ERROR_NE | HAL_UART_ERROR_FE | HAL_UART_ERROR_ORE)) {
            uart_error_cnt++;
        }
        if (huart->RxState == HAL_UART_STATE_READY) {
            HAL_StatusTypeDef uart_receive = HAL_UART_Receive_IT(huart, &rx_byte, sizeof rx_byte);
            if (uart_receive != HAL_OK) {
                uart_error_cnt++;
            }
        }
    }
}

bool uart_rx_get(uint8_t *byte, TickType_t timeout)
{
    for (;;) {
        if (rb_get(&rx_rb, byte)) {
            return true;
        }
        if (ulTaskNotifyTake(pdTRUE, timeout) == 0) {
            return false;
        }
    }
}

uint32_t uart_rx_dropped_count(void) { return dropped_bytes; }
uint32_t uart_rx_error_count(void) { return uart_error_cnt; }