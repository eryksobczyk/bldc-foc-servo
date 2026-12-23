#include "app.h"
#include "FreeRTOS.h"
#include "cli.h"
#include "motion.h"
#include "mt6701.h"
#include "pwm.h"
#include "queue.h"
#include "stm32g4xx_nucleo.h"
#include "task.h"
#include "uart_log.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum { BUTTON_EVENT_PRESSED } button_event_t;

typedef struct {
    button_event_t event;
} button_msg_t;

#define BUTTON_QUEUE_LEN 4U

#define BUTTON_TASK_STACK_WORDS 256U
#define BUTTON_TASK_PRIORITY (tskIDLE_PRIORITY + 2U)

#define LED_TASK_STACK_WORDS 128U
#define LED_TASK_PRIORITY (tskIDLE_PRIORITY + 1U)

#define BUTTON_TASK_PERIOD_MS 10U
#define BUTTON_DEBOUNCE_SAMPLES 3U
#define BUTTON_PRESSED_LEVEL 1

static uint8_t button_queue_storage[BUTTON_QUEUE_LEN * sizeof(button_msg_t)];
static StaticQueue_t button_queue_ctrl;
static QueueHandle_t button_queue;

static StackType_t button_task_stack[BUTTON_TASK_STACK_WORDS];
static StaticTask_t button_task_tcb;
static StackType_t led_task_stack[LED_TASK_STACK_WORDS];
static StaticTask_t led_task_tcb;

static uint32_t button_task_loops;
static uint32_t button_press_count;
static uint32_t button_queue_drops;

static void button_task(void *params);
static void led_task(void *params);

extern UART_HandleTypeDef hlpuart1;
extern TIM_HandleTypeDef htim1;
extern SPI_HandleTypeDef hspi3;

void app_init(void)
{
    log_init(&hlpuart1);
    mt6701_init(&hspi3);
    cli_init(&hlpuart1);
    pwm_init(&htim1);
    motion_init();
    button_queue = xQueueCreateStatic(BUTTON_QUEUE_LEN, sizeof(button_msg_t), button_queue_storage,
                                      &button_queue_ctrl);
    configASSERT(button_queue != NULL);

    TaskHandle_t button_task_handle =
        xTaskCreateStatic(button_task, "button", BUTTON_TASK_STACK_WORDS, NULL,
                          BUTTON_TASK_PRIORITY, button_task_stack, &button_task_tcb);
    configASSERT(button_task_handle != NULL);

    TaskHandle_t led_task_handle =
        xTaskCreateStatic(led_task, "led", LED_TASK_STACK_WORDS, NULL, LED_TASK_PRIORITY,
                          led_task_stack, &led_task_tcb);
    configASSERT(led_task_handle != NULL);
}

static void button_task(void *params)
{
    (void)params;
    TickType_t last_wake = xTaskGetTickCount();
    bool stable_pressed = false;
    uint8_t diff_cnt = 0;

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BUTTON_TASK_PERIOD_MS));
        bool raw_pressed = (BSP_PB_GetState(BUTTON_USER) == BUTTON_PRESSED_LEVEL);
        if (raw_pressed == stable_pressed) {
            diff_cnt = 0;
        } else {
            diff_cnt++;
            if (diff_cnt >= BUTTON_DEBOUNCE_SAMPLES) {
                stable_pressed = raw_pressed;
                diff_cnt = 0;
                if (stable_pressed) {
                    button_press_count++;
                    log_printf("Button pressed %" PRIu32 "\r\n", button_press_count);
                    button_msg_t msg = {.event = BUTTON_EVENT_PRESSED};
                    if (xQueueSend(button_queue, &msg, 0) != pdPASS) {
                        button_queue_drops++;
                    }
                }
            }
        }
        button_task_loops++;
    }
}

static void led_task(void *params)
{
    (void)params;

    for (;;) {
        button_msg_t msg;
        if (xQueueReceive(button_queue, &msg, portMAX_DELAY) == pdPASS) {
            switch (msg.event) {

            case BUTTON_EVENT_PRESSED:
                BSP_LED_Toggle(LED_GREEN);
                break;
            }
        }
    }
}