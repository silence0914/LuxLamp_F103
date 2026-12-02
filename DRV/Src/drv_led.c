//
// Created by wangm on 2026/11/29.
//

#include "../Inc/drv_led.h"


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
}

void DRV_LedPwm_Start(DRV_LedPwm* this) {
    if (this->is_open) { return; }
    HAL_TIM_PWM_Start(this->htim, this->tim_channel);
    this->is_open = true;
}

void DRV_LedPwm_Stop(DRV_LedPwm* this) {
    if (!this->is_open) { return; }
    HAL_TIM_PWM_Stop(this->htim, this->tim_channel);
    this->is_open = false;
}

void DRV_Led_SetBrightnessPwm(DRV_LedPwm* this, uint8_t percent) {
    if (this->htim == NULL) { return; }
    uint32_t compare = (uint32_t) ((float) (this->htim->Init.Period) * (float) percent / 100.0f);
    __HAL_TIM_SET_COMPARE(this->htim, this->tim_channel, compare);
}
