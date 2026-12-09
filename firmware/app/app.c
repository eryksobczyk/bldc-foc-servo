#include "app.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include <stdint.h>

typedef enum { BUTTON_EVENT_PRESSED } button_event_t;

typedef struct {
    button_event_t event;
} button_msg_t;

#define BUTTON_QUEUE_LEN 4U

#define BUTTON_TASK_STACK_WORDS 256U
#define BUTTON_TASK_PRIORITY (tskIDLE_PRIORITY + 2U)
#define BUTTON_TASK_PERIOD_MS 10U

static uint8_t button_queue_storage[BUTTON_QUEUE_LEN * sizeof(button_msg_t)];
static StaticQueue_t button_queue_ctrl;
static QueueHandle_t button_queue;

static StackType_t button_task_stack[BUTTON_TASK_STACK_WORDS];
static StaticTask_t button_task_tcb;
static uint32_t button_task_loops;

static void button_task(void *params);

void app_init(void)
{
    button_queue = xQueueCreateStatic(BUTTON_QUEUE_LEN, sizeof(button_msg_t), button_queue_storage,
                                      &button_queue_ctrl);
    configASSERT(button_queue != NULL);

    TaskHandle_t button_task_handle =
        xTaskCreateStatic(button_task, "button", BUTTON_TASK_STACK_WORDS, NULL,
                          BUTTON_TASK_PRIORITY, button_task_stack, &button_task_tcb);
    configASSERT(button_task_handle != NULL);
}

static void button_task(void *params)
{
    (void)params;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BUTTON_TASK_PERIOD_MS));
        button_task_loops++;
    }
}