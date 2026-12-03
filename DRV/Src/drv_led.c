//
// Created by wangm on 2026/11/29.
//

#include "../Inc/drv_led.h"

#include <stdlib.h>

#define LED_PWM_UPDATE_PERIOD 10

int clamp_int(int val, int min_val, int max_val) {
    if (val < min_val) return min_val;
    if (val > max_val) return max_val;
    return val;
}

void DRV_LedOnOff_Init(DRV_LedOnOff* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_GpioPin_Init(&this->gpio_pin, GPIOx, GPIO_pin);
    DRV_LedOnOff_Off(this);
    this->active_state = active_state;
}

void DRV_LedOnOff_InitF103OnboardOnly(DRV_LedOnOff* this) {
    DRV_LedOnOff_Init(this,GPIOC,GPIO_PIN_13, GPIO_PIN_RESET);
}

void DRV_LedOnOff_On(DRV_LedOnOff* this) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state);
}

void DRV_LedOnOff_Off(DRV_LedOnOff* this) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state == GPIO_PIN_RESET ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void DRV_LedPwm_Init(DRV_LedPwm* this, TIM_HandleTypeDef* htim, uint32_t tim_channel) {
    this->htim = htim;
    this->tim_channel = tim_channel;
    this->is_open = false;
    this->current_pwm = 50;
    this->target_pwm = 50;
    this->dt = 0;
    BSP_Time_Init(&this->timer, LED_PWM_UPDATE_PERIOD);
}

void DRV_LedPwm_Start(DRV_LedPwm* this) {
    if (this->is_open) { return; }
    HAL_TIM_PWM_Start(this->htim, this->tim_channel);
    this->is_open = true;
    DRV_Led_SetBrightnessPwm(this, this->target_pwm);
}

void DRV_LedPwm_Stop(DRV_LedPwm* this) {
    if (!this->is_open) { return; }
    HAL_TIM_PWM_Stop(this->htim, this->tim_channel);
    this->is_open = false;
}

void DRV_LedPwm_Update(DRV_LedPwm* this) {
    if (!this->is_open) { return; }
    if (this->target_pwm == this->current_pwm) { return; }
    if (abs(this->target_pwm - this->current_pwm) < 3) {
        this->current_pwm = this->target_pwm;
    } else {
        this->current_pwm = clamp_int(this->current_pwm + this->dt, 0, 100);
    }

    DRV_Led_SetBrightnessPwm(this, this->current_pwm);
}

uint8_t DRV_LedPwm_GetCurrentPwm(DRV_LedPwm* this) { return this->current_pwm; }

void DRV_LedPwm_GradualChange(DRV_LedPwm* this, uint8_t target_pwm) {
    static uint8_t n = 1000 / LED_PWM_UPDATE_PERIOD;
    this->target_pwm = target_pwm;
    this->dt = clamp_int((this->target_pwm - this->current_pwm) / n, -10, 10);
    if (this->dt == 0) {
        this->dt = this->target_pwm > this->current_pwm ? 1 : -1;
    }
}

void DRV_Led_SetBrightnessPwm(DRV_LedPwm* this, uint8_t percent) {
    if (this->htim == NULL) { return; }
    uint32_t compare = (uint32_t) ((float) (this->htim->Init.Period) * (float) percent / 100.0f);
    __HAL_TIM_SET_COMPARE(this->htim, this->tim_channel, compare);
    this->current_pwm = percent;
    this->target_pwm = percent;
}
