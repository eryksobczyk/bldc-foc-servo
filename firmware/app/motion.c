#include "motion.h"
#include "FreeRTOS.h"
#include "angle.h"
#include "modulation.h"
#include "pwm.h"
#include "task.h"
#include <stdbool.h>

#define MOTION_TASK_STACK_WORDS 256U
#define MOTION_TASK_PRIORITY (tskIDLE_PRIORITY + 3U)
#define MOTION_TASK_PERIOD_MS 1U

static StackType_t motion_task_stack[MOTION_TASK_STACK_WORDS];
static StaticTask_t motion_task_tcb;

static motion_ol_cmd_t motion_ol = {.active = false, .freq_el_hz = 0.0f, .amplitude = 0.0f};

static void motion_task(void *params);

void motion_init(void)
{
    TaskHandle_t motion_task_handle =
        xTaskCreateStatic(motion_task, "motion", MOTION_TASK_STACK_WORDS, NULL,
                          MOTION_TASK_PRIORITY, motion_task_stack, &motion_task_tcb);
    configASSERT(motion_task_handle != NULL);
}

void motion_ol_set(const motion_ol_cmd_t *cmd)
{
    taskENTER_CRITICAL();
    motion_ol.active = cmd->active;
    motion_ol.freq_el_hz = cmd->freq_el_hz;
    motion_ol.amplitude = cmd->amplitude;
    taskEXIT_CRITICAL();
}

void motion_ol_get(motion_ol_cmd_t *cmd)
{
    taskENTER_CRITICAL();
    cmd->active = motion_ol.active;
    cmd->freq_el_hz = motion_ol.freq_el_hz;
    cmd->amplitude = motion_ol.amplitude;
    taskEXIT_CRITICAL();
}

static void motion_task(void *params)
{
    (void)params;
    TickType_t last_wake = xTaskGetTickCount();
    motion_ol_cmd_t task_motion_ol = {.active = false, .freq_el_hz = 0.0f, .amplitude = 0.0f};
    bool was_active = false;
    float angle = 0.0f;
    float step = 0.0f;
    modulation_duty_t duty = {0};

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(MOTION_TASK_PERIOD_MS));

        motion_ol_get(&task_motion_ol);

        if (!was_active && task_motion_ol.active) {

            angle = 0.0f;
            pwm_set_duty(0.5f, 0.5f, 0.5f);
            pwm_enable(true);
            was_active = true;

        } else if (was_active && task_motion_ol.active) {

            step = TWO_PI * task_motion_ol.freq_el_hz * MOTION_TASK_PERIOD_MS / 1000.0f;
            angle = angle_wrap_rad(angle + step);
            if (task_motion_ol.amplitude <= MOTION_OL_AMPLITUDE_MAX) {
                duty = modulation_sine(angle, task_motion_ol.amplitude);
            } else {
                duty = modulation_sine(angle, MOTION_OL_AMPLITUDE_MAX);
            }

            pwm_set_duty(duty.u, duty.v, duty.w);

        } else if (was_active && !task_motion_ol.active) {

            pwm_enable(false);
            was_active = false;
        }
    }
}