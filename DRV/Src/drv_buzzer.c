//
// Created by wangm on 2026/11/30.
//

#include "../Inc/drv_buzzer.h"

void DRV_Buzzer_Init(DRV_Buzzer* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_GpioPin_Init(&this->gpio_pin, GPIOx, GPIO_pin);
    this->active_state = active_state;
    DRV_Buzzer_Off(this);
}

void DRV_Buzzer_On(DRV_Buzzer* this) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state);
}

void DRV_Buzzer_Off(DRV_Buzzer* this) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state == GPIO_PIN_RESET ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
