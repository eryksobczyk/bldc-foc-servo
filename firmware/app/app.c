#include "app.h"
#include "FreeRTOS.h"
#include "queue.h"
#include <stdint.h>

typedef enum { BUTTON_EVENT_PRESSED } button_event_t;

typedef struct {
    button_event_t event;
} button_msg_t;

#define BUTTON_QUEUE_LEN 4U

static uint8_t button_queue_storage[BUTTON_QUEUE_LEN * sizeof(button_msg_t)];
static StaticQueue_t button_queue_ctrl;
static QueueHandle_t button_queue;

void app_init(void)
{
    button_queue = xQueueCreateStatic(BUTTON_QUEUE_LEN, sizeof(button_msg_t), button_queue_storage,
                                      &button_queue_ctrl);
    configASSERT(button_queue != NULL);
}
