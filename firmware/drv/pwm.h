#ifndef PWM_H
#define PWM_H

#include "stm32g4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool enabled;
    uint32_t ccr_u;
    uint32_t ccr_v;
    uint32_t ccr_w;
    uint32_t arr;
} pwm_state_t;

void pwm_init(TIM_HandleTypeDef *htim);
void pwm_set_duty(float duty_u, float duty_v, float duty_w);
void pwm_enable(bool enable);
void pwm_get_state(pwm_state_t *state);

#endif /*PWM_H*/