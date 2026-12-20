#include "pwm.h"
#include "FreeRTOS.h"
#include "main.h"
#include "stm32g4xx_hal.h"
#include "task.h"
#include <math.h>
#include <stdint.h>

#define PWM_DUTY_MAX 1.0f

static TIM_HandleTypeDef *tim_handle;
static bool pwm_enabled = false;

static float clamp_duty(float value)
{
    if (isnan(value) != 0) {
        return 0.0f;
    }
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > PWM_DUTY_MAX) {
        return PWM_DUTY_MAX;
    }
    return value;
}

void pwm_init(TIM_HandleTypeDef *htim)
{
    tim_handle = htim;
    pwm_set_duty(0, 0, 0);
    pwm_enable(false);
    HAL_StatusTypeDef pwm1_status = HAL_TIM_PWM_Start(htim, TIM_CHANNEL_1);
    HAL_StatusTypeDef pwm2_status = HAL_TIM_PWM_Start(htim, TIM_CHANNEL_2);
    HAL_StatusTypeDef pwm3_status = HAL_TIM_PWM_Start(htim, TIM_CHANNEL_3);
    configASSERT(pwm1_status == HAL_OK);
    configASSERT(pwm2_status == HAL_OK);
    configASSERT(pwm3_status == HAL_OK);
}

void pwm_set_duty(float duty_u, float duty_v, float duty_w)
{
    duty_u = clamp_duty(duty_u);
    duty_v = clamp_duty(duty_v);
    duty_w = clamp_duty(duty_w);

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(tim_handle);

    uint32_t ccr_u = (uint32_t)((arr * duty_u) + 0.5f);
    uint32_t ccr_v = (uint32_t)((arr * duty_v) + 0.5f);
    uint32_t ccr_w = (uint32_t)((arr * duty_w) + 0.5f);

    __HAL_TIM_SET_COMPARE(tim_handle, TIM_CHANNEL_1, ccr_u);
    __HAL_TIM_SET_COMPARE(tim_handle, TIM_CHANNEL_2, ccr_v);
    __HAL_TIM_SET_COMPARE(tim_handle, TIM_CHANNEL_3, ccr_w);
}

void pwm_enable(bool enable)
{
    if (enable) {
        HAL_GPIO_WritePin(EN_U_GPIO_Port, EN_U_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(EN_V_GPIO_Port, EN_V_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(EN_W_GPIO_Port, EN_W_Pin, GPIO_PIN_SET);
        pwm_enabled = true;
    } else {
        HAL_GPIO_WritePin(EN_U_GPIO_Port, EN_U_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(EN_V_GPIO_Port, EN_V_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(EN_W_GPIO_Port, EN_W_Pin, GPIO_PIN_RESET);
        pwm_set_duty(0.0f, 0.0f, 0.0f);
        pwm_enabled = false;
    }
}

void pwm_get_state(pwm_state_t *state)
{
    state->enabled = pwm_enabled;
    state->ccr_u = __HAL_TIM_GET_COMPARE(tim_handle, TIM_CHANNEL_1);
    state->ccr_v = __HAL_TIM_GET_COMPARE(tim_handle, TIM_CHANNEL_2);
    state->ccr_w = __HAL_TIM_GET_COMPARE(tim_handle, TIM_CHANNEL_3);
    state->arr = __HAL_TIM_GET_AUTORELOAD(tim_handle);
}