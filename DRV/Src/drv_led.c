//
// Created by wangm on 2026/11/29.
//

#include "../Inc/drv_led.h"

void DRV_Led_Init(DRV_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_GpioPin_Init(&this->gpio_pin, GPIOx, GPIO_pin);
    this->active_state = active_state;
}

void DRV_Led_InitF103OnboardOnly(DRV_Led* this) {
    DRV_Led_Init(this,GPIOC,GPIO_PIN_13, GPIO_PIN_RESET);
}

void DRV_Led_On(DRV_Led* this) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state);
}

void DRV_Led_Off(DRV_Led* this) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state == GPIO_PIN_RESET ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
