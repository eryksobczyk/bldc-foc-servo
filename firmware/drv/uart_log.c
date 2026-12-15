#include "uart_log.h"
#include "FreeRTOS.h"
#include "ring_buffer.h"
#include "task.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define LOG_TX_BUFFER_SIZE 1024U

static uint8_t tx_storage[LOG_TX_BUFFER_SIZE];
static ring_buffer_t tx_rb;
static UART_HandleTypeDef *log_huart;
static volatile bool tx_busy;
static volatile size_t tx_chunk_len;
static volatile uint32_t dropped_msgs;

void log_init(UART_HandleTypeDef *huart)
{
    log_huart = huart;
    rb_init(&tx_rb, tx_storage, sizeof tx_storage);
    tx_busy = false;
    tx_chunk_len = 0;
    dropped_msgs = 0;
}

static void try_start_tx(void)
{
    if (tx_busy) {
        return;
    }
    const uint8_t *data = NULL;
    tx_chunk_len = rb_peek_contiguous(&tx_rb, &data);
    if (tx_chunk_len == 0) {
        return;
    }
    tx_busy = true;
    if (HAL_UART_Transmit_DMA(log_huart, data, (uint16_t)tx_chunk_len) != HAL_OK) {
        tx_busy = false;
        return;
    }
    return;
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (log_huart == huart) {
        rb_consume(&tx_rb, tx_chunk_len);
        tx_busy = false;
        try_start_tx();
    }
}

bool log_write(const char *data, size_t len)
{
    taskENTER_CRITICAL();
    if (rb_free(&tx_rb) < len) {
        dropped_msgs++;
        taskEXIT_CRITICAL();
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        rb_put(&tx_rb, (uint8_t)data[i]);
    }
    try_start_tx();
    taskEXIT_CRITICAL();
    return true;
}

void log_printf(const char *fmt, ...)
{
    char line[128];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n < 0) {
        return;
    } else if ((size_t)n < sizeof line) {
        log_write(line, (size_t)n);
    } else {
        log_write(line, sizeof line - 1);
    }
}

uint32_t log_dropped_count(void) { return dropped_msgs; }